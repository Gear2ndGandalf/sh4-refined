// v3.84 SEP: the distance fog's frame code, moved unchanged from dof.inc (v3.83.0 dof.inc:2578-2967). Included from
// sh4windowmod.c right after dof.inc; DofFrameC (dof.inc) calls FogFrame / FogFail through the two forward declarations there.
// v3.84 MERGE: g_fogGround / g_fogCutscenes (and fogwisp.inc's g_fogWisps) are fxrows.inc's mirrors of the Environment > Fog rows
// ---------------------------------------------------------------- v3.80 E4: the distance fog (BUILD_PLAN 4.1, fog_sim.h)
// Pass order in the frame: this hook (0x4EFBCA, after the world draw, before the light grid): FogFrame (the fog over the
// scene) -> DofFrame (its copy of the back buffer, so the fog blurs with the scene: D9) -> Item Shine / body marks; later
// the bloom / grade, the lens, the Filter and the HUD. The fog: FOG_SLICES depth-tested flat quads on the game's own target
// and depth (no target, viewport, texture or stencil of ours: fog_sim.h's header), every state saved and put back by
// DofCtxSave / DofCtxRestore (DofFrameC's handler: DofCtxRescue). It runs before DofFrame's early returns, so it works with
// In Play Off, and it runs the room's depth probe itself when depth of field does not (shared verdict: flat or player-only
// depth = no fog in this room, logged).
static float g_fogK;                     // the eased strength 0..1 (fog_sim.h FogGateStep: its contract, v3.88 G)
static FogGateMem g_fogGm = FOG_GATE_MEM0;  // v3.88 G: the last frame's gate ...
static LONG g_fogGmFrame = -1;           // ... and its g_fxFrame
#define FOG_GAP_N 30                     // v3.88 G: this many pictures without this hook: a load, a movie, the title (as "not in play")
static FogRoomsT g_fogRooms;             // v3.88 G: what each room's depth probe said in this session ...
static FogRoomT *g_fogRoomMem;           // ... this room's entry (NULL: its first visit, not answered yet)
static int g_fogRoomSaid;                // ... this visit's answer is in it
static float g_fogHoleWas = FOG_HOLE_ALL;  // v3.88 G: the hole depth of the last drawn frame (FOGG_UNGUESS keeps it)
static float FogStrengthNow(void) { return g_fogK; }  // v3.88 G: post.inc's pause check line
static LONGLONG g_fogLastT;
static int g_fogFailed;                  // a fault or a failed draw: off for the session
static int g_fogGateWas = -1;            // the last gate logged in this room
static DWORD g_fogRoom = 0xFFFFFFFFu;
static unsigned g_fogElig, g_fogDrawnN, g_fogFirst;
static int g_fogSpiritSeen;              // v3.80 E4b: the first frame kept out of Spirit Vision was logged (once a session)
static int g_fogGuardWas = -1;           // v3.81 F1: the last hole-guard state logged (dof_sim.h DofFogHoleGuard)
static float g_fogWind[FOG_SLICES_MAX][2][2];  // v3.81 F2: Complex Fog's wind phases (slice, stage, u / v), 0..1
static int g_fogCplxOff;                 // v3.81 F2: a fault reading the camera's matrices: Complex draws as Simple this session
static unsigned g_fogCplxN;              // v3.81 F2: frames drawn with Complex Fog (the first is logged)
static int g_fogCplxHzWas = -2;          // v3.81 F2: the last horizon state logged (verbose)
static float g_fogCutT;                  // v3.84 CPLX: the cut-scene close-up rule's blend 0..1 (fog_sim.h FogCutEase)
static unsigned g_fogCutN;               // v3.84 CPLX: frames drawn in a cut-scene (the first is logged)
// v3.81 F2: Complex Fog's frame: the wind (dt), the camera's yaw / pitch and the horizon from the game's view matrix 0xF4E720 and
// projection 0xF4E760 (flipY x proj; the same reads as Spirit Vision's depth fit, screenfx.inc). A fault: Complex off for the
// session (logged once). No usable projection: a flat band (gs 0); the drift and parallax still run
static void FogCplxFrame(FogCplxFrameT *cf, int n, int spec, float dt, const float wind[2])  // v3.89 FA: + wind (FogLookT)
{
    float V[16], P[16], yaw = 0.0f, pitch = 0.0f;
    int ys = 1, i, st, ax, pOk;
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
        memcpy(P, (const void *)0xF4E760, sizeof P);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogCplxOff = 1;
        Log("fog: Complex Fog draws as Simple for this session: reading the camera's matrices (00F4E720 / 00F4E760) faulted");
        return;
    }
    pOk = _finite(P[5] + P[10] + P[11] + P[14]) && fabsf(P[11]) > 0.5f && P[10] != 0.0f && P[10] != 1.0f;
    if (!pOk || !FogHorizon(V, P, &cf->yh, &cf->gs)) cf->yh = 0.5f, cf->gs = 0;
    if (!FogCamAngles(V, &yaw, &pitch, &ys)) yaw = pitch = 0.0f, ys = 1;
    if (cf->gs != g_fogCplxHzWas) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 20))
            LogV("fog: Complex Fog: %s (horizon at %.2f of the screen's height, yaw %.2f, pitch %.2f)", cf->gs > 0 ? "the ground below the horizon" :
                 cf->gs < 0 ? "the ground ABOVE the horizon (the camera upside down?)" : "no horizon (flat bands)", cf->yh, yaw, pitch);
        g_fogCplxHzWas = cf->gs;
    }
    for (i = 0; i < n && i < FOG_SLICES_MAX; ++i)
        for (st = 0; st < 2; ++st) {
            for (ax = 0; ax < 2; ++ax) {
                float d = FogCplxWindStep(g_fogWind[i][st][ax], i, n, st, ax, spec, dt) - g_fogWind[i][st][ax];
                d = d > 0.5f ? d - 1.0f : d < -0.5f ? d + 1.0f : d;  // v3.89 FA: (the step without the wrap)
                g_fogWind[i][st][ax] = FogWrap01(g_fogWind[i][st][ax] + d * wind[ax]);
            }
            FogCplxOffset(i, n, st, g_fogWind[i][st], yaw, pitch, ys, &cf->off[i][st][0], &cf->off[i][st][1]);
        }
}
static void FogCrvOff(void);  // fix round 2 (Codex p2 P2-1): below (the exported curve: "no fog")
static void FogFail(const char *why)
{
    FogCrvOff();  // fix round 2 (Codex p2 P2-1): a fault inside FogDraw (DofFrameC's handler) leaves no curve for this frame's sprites
    if (g_fogFailed) return;
    g_fogFailed = 1, g_fogK = 0.0f, g_fogWantsFill = 0;
    Log("fog: off for this session: %s (nothing is drawn from now on; depth of field is not affected)", why);
}
// the special filter in use (D10): FOGX_*. v3.102.0: none in a cutscene that Cutscene Filter Off leaves without a filter (Infrared Vision's lamp stood there alone:
// nearly black), as dark.inc DrkEase
static int FogSpecNow(void)
{
    const int f = g_fxOn && !FxCutOff() ? (int)g_fx[FX_FILTER] : FXF_NONE;
    return f == FXF_NV || f == FXF_NVMONO ? FOGX_NV : f == FXF_THERMAL ? FOGX_THERMAL : f == FXF_GHOST ? FOGX_SPIRIT :
           f == FXF_IRFILM ? FOGX_IR : FOGX_NONE;  // v3.81 F1: Infrared Vision (ini word "Infrared Film")
}
// ---------------------------------------------------------------- v3.84 GRID: the light grid under the fog (foglit_sim.h)
// The game's light grid 0x433F00 (`call 433F00` at 0x4EFBDC, after this hook) ends `pop esi; jmp 433C70` (0x433F2E): its bytes
// are computed (0x433910) and then drawn (0x433C70). That tail jump goes to hkFogGrid, which runs FogGridC and jumps on to
// 0x433C70: FogGridC copies the 204 cells' two byte colours (the lit fog's light, read by the NEXT frame's fog: the 256 KB
// block behind *0x6122F0 is shared with other code, so the fog never reads it itself) and, only when the fog drew THIS frame
// (armed by FogFrame), scales both colours by FogGridDim. Installed the first time the fog draws (game thread, between
// 0x4EFBCA and 0x4EFBDC: 0x433F00 is not running); with the fog off (or never on) the grid draws exactly the game's bytes.
// Byte checks: 0x433F00 .. 0x433F34 (the whole function) and the caller 0x4EFBDC; any mismatch: no patch, one line, the fog
// draws as before (and Scatter stays flat). A fault reading the records: FogGridC does nothing more this session.
// v3.86 LT: 0x4EFBDC may also be Refined's own Thermal hook (screenfx.inc hkThGrid, in at the start: it calls 0x433F00 itself, so
// the tail runs as planned). v3.84.0 .. v3.85.0 asked for the stock bytes there and so refused themselves in every session.
// + a second site: `call 4337D0` at 0x433C50 (in 0x433B70, once per grid lamp, before the bytes are computed) -> hkFogGridLamp:
// the lamp's colour x T^2, T = what the fog leaves at the lamp's own depth. With it in place FogGridC scales nothing.
#include "foglit_sim.h"
static int DrkPicture(void);    // v3.91 GLOW: dark.inc (included later)
static float DrkPitch(void);
static float DrkGlow(int own);
static float DrkFog(void);
static int DrkSkyDone(void);     // v3.91.3 SKY
static DWORD g_fogGridNext = 0x433C70;   // the tail jump's own target (checked)
static int g_fogGridOn;                  // 0 not tried, 1 in place, -1 refused (byte check or write)
static int g_fogGridFault;               // a fault in FogGridC: it only jumps on from now (the game's grid)
static FogGridArmT g_fogGridArm = { -1 };  // the frame (g_fxFrame) the fog drew in and wants the grid dimmed (v3.84 FIX1 F8: foglit_sim.h FogArm*)
static FogLampStatT g_fogLampStat;       // v3.86 LT: the lamps of this frame's grid (the room's log line)
static void FogGridVisit(void) { FogArmVisit(&g_fogGridArm), g_fogLampStat.n = 0; }  // v3.84 FIX1 F8: dof.inc DofFrameC's entry (0x4EFBCA), every pass
static float g_fogGridDimN = 1.0f, g_fogGridDimF = 1.0f;  // FogGridDim of the near (rgb1) / far (rgb0) colours (v3.86 LT: the fallback)
static int g_fogLampOn;                  // v3.86 LT: 0x433C50 is ours (each lamp dimmed at its depth)
static int g_fogLampFault;               // v3.86 LT: a fault or a value that is not a number: lamps undimmed there, the sums scaled instead
static FogPlanT g_fogIrLamp;             // v3.86 LT: Infrared Vision's black falloff this frame (was FogFrame's own static) ...
static LONG g_fogIrLampFrame = -1;       // ... and the g_fxFrame it was made in
static float FogLampTNow(const float *pos);  // v3.86 LT: below (it reads this frame's curve)
static float g_fogLampP = 2.0f;          // v3.89 FB: a lamp's glow x T ^ this (FogLampK's 2; a fog type's own: Black Fog swallows lamps)
static FogGridCopyT g_fogGridCopy;       // the last copied cells (game thread only)
static int g_fogGridHave;                // the copy holds a frame's cells
static LONG g_fogGridStamp;              // ... of this frame
static unsigned g_fogGridDimmedN;        // frames dimmed (the first is logged)
static void __cdecl FogGridC(void)
{
    const LONG now = g_fxFrame;
    int arm;
    BYTE *base;
    int i, ch;
    if (g_fogGridOn != 1 || g_fogGridFault) return;
    arm = FogArmTake(&g_fogGridArm, (long)now);  // v3.84 FIX1 F8: once, and only after this pass's fog drew (0x433F00's only caller)
    float drkG = 1.0f, drkH = 1.0f;  // v3.91 GLOW: the Darkness: the glow left, and what the far haze takes on top of it
    __try {
        if (DrkPicture()) {
            const float g = DrkGlow(0), p = DrkPitch(), d = g + (1.0f - g) * p;
            drkG = g;
            drkH = d > 0.0f ? DrkFog() / d : 0.0f;  // lamps dimmed one by one: together the haze is left x DrkFog()
        }
        base = *(BYTE *const volatile *)0x6122F0;
        if (!FogGridPtrOk((unsigned long)(ULONG_PTR)base)) {
            static int s_seen;
            g_fogGridHave = 0;
            if (!s_seen++) Log("fog: the light grid's records pointer (006122F0 = %p) is not usable: the grid is not dimmed and Scatter "
                               "stays flat while it is (logged once)", (void *)base);
            return;
        }
        // v3.86 LT: with the lamp hook the cells carry the fog already (nothing scaled here); without it (the call site not ours, or
        // after a fault in it: from the next frame) both sums are scaled as before. The copy for Scatter is what is drawn either way
        const int sums = arm && (!g_fogLampOn || (g_fogLampFault && !g_fogLampStat.n));
        for (i = 0; i < FOG_GRID_N; ++i) {
            BYTE *const r = base + i * FOG_GRID_REC;
            if (sums)
                for (ch = 0; ch < 3; ++ch) {
                    r[FOG_GRID_RGB1 + ch] = FogGridScaleByte(r[FOG_GRID_RGB1 + ch], g_fogGridDimN);
                    r[FOG_GRID_RGB0 + ch] = FogGridScaleByte(r[FOG_GRID_RGB0 + ch], g_fogGridDimF);
                }
            if (!g_fogLampOn && drkG < 1.0f)  // v3.91 GLOW: no lamp hook: the sums as a whole
                for (ch = 0; ch < 3; ++ch) {
                    r[FOG_GRID_RGB1 + ch] = FogGridScaleByte(r[FOG_GRID_RGB1 + ch], drkG);
                    r[FOG_GRID_RGB0 + ch] = FogGridScaleByte(r[FOG_GRID_RGB0 + ch], drkG);
                }
            for (ch = 0; ch < 3; ++ch) g_fogGridCopy.near_[i][ch] = r[FOG_GRID_RGB1 + ch], g_fogGridCopy.far_[i][ch] = r[FOG_GRID_RGB0 + ch];
            if (drkH < 1.0f)  // v3.91 GLOW: after the copy: Scatter's lamp light keeps the glow's strength
                for (ch = 0; ch < 3; ++ch) r[FOG_GRID_RGB0 + ch] = FogGridScaleByte(r[FOG_GRID_RGB0 + ch], drkH);
        }
        g_fogGridHave = 1, g_fogGridStamp = now;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogGridFault = 1, g_fogGridHave = 0;
        Log("fog: reading the light grid's records faulted: the grid draws as the game's and Scatter stays flat for this session");
        return;
    }
    if (arm && !g_fogGridDimmedN++) {
        if (g_fogLampOn && !g_fogLampFault)
            Log("fog: the light grid dimmed under the fog, lamp by lamp: first frame (%d lamp(s))", g_fogLampStat.n);
        else
            Log("fog: the light grid dimmed under the fog: first frame (near glow x %.2f, far glow x %.2f)", g_fogGridDimN, g_fogGridDimF);
    }
    if (arm && g_fogLampStat.n) {  // v3.86 LT: once a room visit
        static DWORD s_room = 0xFFFFFFFFu;
        static volatile LONG s_q;
        if (g_fogRoom != s_room) {
            s_room = g_fogRoom;
            if (LogQuota(&s_q, 200))
                LogV("fog: stage %lX room %lX: %d lamp(s) of the light grid dimmed at their own depth: nearest w %.0f, farthest w %.0f, the "
                     "fog leaves %.2f of the dimmest one", s_room >> 16, s_room & 0xFFFF, g_fogLampStat.n, g_fogLampStat.wMin,
                     g_fogLampStat.wMax, g_fogLampStat.tMin);
        }
    }
    g_fogLampStat.n = 0;
}
// v3.91 GLOW: 1 = the grid lamp at pos is the player's own (0x10A5040: torch, stun gun, Eileen's shots; dark.inc DrkLamps). The place is
// the game's bit-for-bit copy of the light slot's (0x4212C0)
static int FogLampOwn(const float *pos)
{
    int i;
    if (*(volatile DWORD *)0x10A5090 != 0x10A5040) return 0;
    i = *(volatile int *)0x10A5094;
    return i >= 0 && i < 32 && memcmp(pos, (const void *)(ULONG_PTR)(0x12E4280u + 0xC0u * (unsigned)i + 0x20u), 12) == 0;
}
// v3.86 LT: 433C50 was `call 4337D0` (cdecl, the caller pops: add one lamp to the grid's 204 points): pos = the lamp in the world
static void __cdecl hkFogGridLamp(const float *pos, float strength, const void *u, float r, float g, float b)
{
    const float T = FogLampTNow(pos);
    PvvLamp(pos, strength, r, g, b);  // v3.86 PV2: kept for Preview Live in a pause's frame only
    if (T < 1.0f) {  // (exactly 1: the game's own call, untouched)
        const float k = g_fogLampP == 2.0f ? FogLampK(T) : powf(T, g_fogLampP);  // v3.89 FB
        r *= k, g *= k, b *= k;
    }
    __try {  // v3.91 GLOW: the grid's bytes are 80 x root(sum): the colour x glow^2 leaves glow on the screen
        if (DrkPicture()) {
            const float d = DrkGlow(FogLampOwn(pos));
            if (d < 1.0f) r *= d * d, g *= d * d, b *= d * d;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    ((void(__cdecl *)(const float *, float, const void *, float, float, float))(ULONG_PTR)0x4337D0)(pos, strength, u, r, g, b);
}
static __declspec(naked) void hkFogGrid(void)  // 433F2E: was `jmp 433C70` (the tail of 0x433F00; esi already popped)
{
    __asm {
        pushad
        pushfd
        call FogGridC
        popfd
        popad
        jmp dword ptr [g_fogGridNext]
    }
}
// v3.86 LT: whose hook a branch at va is, for the log ("stock" bytes are not asked for here)
static void FogWho(DWORD va, char *out, int n)
{
    HMODULE m = NULL;
    char path[MAX_PATH];
    const char *f;
    DWORD to = 0;
    path[0] = 0;
    __try {
        const BYTE *p = (const BYTE *)(ULONG_PTR)va;
        if (p[0] == 0xE8 || p[0] == 0xE9) to = va + 5 + *(const DWORD *)(p + 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        to = 0;
    }
    if (to && GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(ULONG_PTR)to, &m) && m)
        GetModuleFileNameA(m, path, sizeof path), path[sizeof path - 1] = 0;
    f = strrchr(path, '\\');
    if (!to) _snprintf_s(out, n, _TRUNCATE, "other bytes, no call or jump");
    else if (m == g_self) _snprintf_s(out, n, _TRUNCATE, "SH4 Refined's own hook to %08lX", to);
    else _snprintf_s(out, n, _TRUNCATE, "a branch to %08lX in %s", to, path[0] ? (f ? f + 1 : path) : "no module (a code cave)");
}
// v3.86 LT: 1 = the call at va goes to fn (one of our own hooks)
static int FogCallIs(DWORD va, const void *fn)
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)va;
    return p[0] == 0xE8 && va + 5 + *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)fn;
}
// v3.86 LT: a branch written and read back (v3.84 FIX1 F7's block, now for both sites): 1 in place, 0 not written, -1 not read back
static int FogBranch(DWORD va, BYTE op, const void *to)
{
    const LONG rf0 = g_lhPokeRestoreFails;
    BYTE want[5];
    int back = 0;
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5u);
    want[0] = op, memcpy(want + 1, &rel, 4);
    if (!PokeBranch(va, op, to, 5)) return 0;
    __try {
        back = memcmp((const void *)(ULONG_PTR)va, want, 5) == 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        back = 0;
    }
    if (!back) return -1;
    if (g_lhPokeRestoreFails != rf0)
        Log("fog: %08lX: the code page's old protection could not be put back after the write (it stays writable); the hook is in place "
            "and read back as written (logged once)", va);
    return 1;
}
static void FogGridInstall(void)
{
    static const Site kFn = { 0x433F00, { 0xE8, 0xAB, 0x4E, 0x0C, 0x00, 0x85, 0xC0, 0x75, 0x2B, 0x56, 0xE8, 0x71, 0x9E, 0x12, 0x00, 0x8B,
                                          0xF0, 0x85, 0xF6, 0x74, 0x1E, 0xE8, 0xE6, 0xF3, 0xFF, 0xFF, 0xE8, 0x71, 0xF4, 0xFF, 0xFF, 0x56 }, 32 };
    static const Site kTail = { 0x433F20, { 0xE8, 0x4B, 0xFC, 0xFF, 0xFF, 0x83, 0xC4, 0x04, 0xE8, 0xE3, 0xF9, 0xFF, 0xFF, 0x5E, 0xE9, 0x3D,
                                            0xFD, 0xFF, 0xFF, 0x5E, 0xC3 }, 21 };  // ... call 433910; pop esi; jmp 433C70; pop esi; ret
    static const Site kCall = { 0x4EFBDC, { 0xE8, 0x1F, 0x43, 0xF4, 0xFF }, 5 };  // call 433F00 (the frame's grid call)
    // v3.86 LT: push ecx; push ED83B0; lea edx,[esp+38]; push 1.0; push edx; mov [esp+4C],1.0; call 4337D0; add esp,20
    static const Site kLamp = { 0x433C38, { 0x51, 0x68, 0xB0, 0x83, 0xED, 0x00, 0x8D, 0x54, 0x24, 0x38, 0x68, 0x00, 0x00, 0x80, 0x3F, 0x52,
                                            0xC7, 0x44, 0x24, 0x4C, 0x00, 0x00, 0x80, 0x3F, 0xE8, 0x7B, 0xFB, 0xFF, 0xFF, 0x83, 0xC4, 0x20 }, 32 };
    int st, fnOk, callOk;
    if (g_fogGridOn) return;
    g_fogGridOn = -1;
    fnOk = SiteOk(&kFn) && SiteOk(&kTail);
    callOk = (g_thGridHook && FogCallIs(0x4EFBDC, (const void *)hkThGrid)) || SiteOk(&kCall);  // v3.86 LT: our Thermal hook, or stock
    if (!fnOk || !callOk) {
        char who[96];
        FogWho(!fnOk ? 0x433F00 : 0x4EFBDC, who, sizeof who);
        Log("fog: the light grid (%s) is not the game's code (%s): not hooked; lamp glow is not dimmed by the fog and Scatter stays flat",
            !fnOk ? "00433F00 .. 00433F34" : "its call 004EFBDC", who);
        return;
    }
    st = FogBranch(0x433F2E, 0xE9, (const void *)hkFogGrid);  // v3.84 FIX1 (F7, Codex GRID-PROTECT-001): read back
    if (st <= 0) {  // (the hook is not counted as in place: g_fogGridOn stays -1, FogGridC never runs its work)
        Log("fog: 00433F2E %s: the light grid is not dimmed by the fog and Scatter stays flat", st ? "did not read back as written" :
            "could not be written");
        return;
    }
    g_fogGridOn = 1;
    Log("fog: light grid hooked (00433F2E, the tail of 00433F00 before its draw 00433C70; its call 004EFBDC is %s): its glow is dimmed "
        "wherever the fog draws; Scatter lights the fog from its cells", g_thGridHook ? "Thermal Vision's hook" : "the game's");
    if (!SiteOk(&kLamp)) {
        char who[96];
        FogWho(0x433C50, who, sizeof who);
        Log("fog: the light grid's lamps (00433C50) are not the game's code (%s): the glow is dimmed as a whole, not lamp by lamp", who);
    } else if ((st = FogBranch(0x433C50, 0xE8, (const void *)hkFogGridLamp)) <= 0) {
        Log("fog: 00433C50 %s: the glow is dimmed as a whole, not lamp by lamp", st ? "did not read back as written" : "could not be written");
    } else {
        g_fogLampOn = 1;
        Log("fog: the light grid's lamps hooked (00433C50): each lamp's glow fades with the fog at its own depth");
    }
}
// v3.91 GLOW: the game's two FOGCOLOR writes in play (422646: the room's fog per object; 4272D2: the figures'): `call [dev+0xC8]`
// (SetRenderState, 6 bytes) -> hkStockFogColor. The two writes of white (4028B2, 426E7E) switch the fog off and are left alone
static int g_fogStockOn;  // 0 not tried, 1 both in place, -1 refused
static HRESULT __stdcall hkStockFogColor(void *dev, DWORD state, DWORD v)
{
    __try {
        const float k = DrkFog();
        if (k < 1.0f)
            v = (v & 0xFF000000u) | (DWORD)((float)(v >> 16 & 255u) * k + 0.5f) << 16 | (DWORD)((float)(v >> 8 & 255u) * k + 0.5f) << 8 |
                (DWORD)((float)(v & 255u) * k + 0.5f);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return ((HRESULT(__stdcall *)(void *, DWORD, DWORD))(*(void ***)dev)[50])(dev, state, v);
}
static void FogStockInstall(void)
{
    static const Site kRoom = { 0x422639, { 0x8B, 0x0D, 0xF0, 0x83, 0xED, 0x00, 0xA1, 0x94, 0x7D, 0x6E, 0x00, 0x8B, 0x10, 0x51, 0x6A, 0x22,
                                            0x50, 0xFF, 0x92, 0xC8, 0x00, 0x00, 0x00 }, 23 };
    static const Site kFig = { 0x4272C5, { 0x8B, 0x15, 0x2C, 0xE8, 0xF4, 0x00, 0xA1, 0x94, 0x7D, 0x6E, 0x00, 0x8B, 0x08, 0x52, 0x6A, 0x22,
                                           0x50, 0xFF, 0x91, 0xC8, 0x00, 0x00, 0x00 }, 23 };
    int a, b;
    if (g_fogStockOn) return;
    g_fogStockOn = -1;
    if (!SiteOk(&kRoom) || !SiteOk(&kFig)) {
        Log("darkness: the game's fog colour writes (00422639, 004272C5) are not the game's code: not hooked; the game's own fog stays bright");
        return;
    }
    a = PokeBranch(0x42264A, 0xE8, (const void *)hkStockFogColor, 6);
    b = PokeBranch(0x4272D6, 0xE8, (const void *)hkStockFogColor, 6);
    if (a && b) g_fogStockOn = 1;
    Log(a && b ? "darkness: the game's fog colour is dimmed with the Darkness (0042264A, 004272D6)" :
                 "darkness: the game's fog colour: a write failed (0042264A / 004272D6): it stays bright there");
}
// v3.91 GLOW: FogFrame's entry, every picture, with the Fog row Off too: the grid and fog colour hooks once the darkness is first drawn
static void FogDrkHooks(void)
{
    __try {
        if (!DrkPicture()) return;
        FogGridInstall();
        FogStockInstall();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_said;
        if (!s_said++) Log("darkness: the glow and fog hooks faulted while they were placed (logged once)");
    }
}
// v3.84 GRID: Scatter's lit fog for one frame: the vertex colours of the 17 x 12 grids (fog colour + the lamp term)
typedef struct { unsigned rgb[FOG_GRID_ROWS][FOG_GRID_COLS], base; int scat, spec; float k, cap; } FogLitT;  // v3.89 FA: + what it was made of; FB: k, cap: a fog type's own (0: by scat)
static int g_fogLitWhyWas = -1;          // the last "Scatter not lit this frame" reason logged
static unsigned g_fogLitN;               // frames drawn lamp-lit (the first is logged)
static void FogLitBuild(FogLitT *lt, unsigned base, int scat, int spec)
{
    int c, r;
    lt->base = base, lt->scat = scat, lt->spec = spec;
    for (r = 0; r < FOG_GRID_ROWS; ++r)
        for (c = 0; c < FOG_GRID_COLS; ++c) {
            float L[3];
            FogLitSample(&g_fogGridCopy, c, r, L);
            lt->rgb[r][c] = lt->cap > 0.0f ? FogLitColourK(base, L, lt->k, lt->cap, spec) : FogLitColour(base, L, scat, spec, 0);  // v3.89 FB
            if (g_fogDrkK < 1.0f) {  // v3.91 GLOW: lit - base is the lamps' share; only the base sinks
                const unsigned was = base & 0xFFFFFFu, now = FogDim(was);
                unsigned v = lt->rgb[r][c], out = v & 0xFF000000u;
                int sh;
                for (sh = 0; sh < 24; sh += 8) {
                    const int x = (int)(v >> sh & 255u) - (int)((was >> sh & 255u) - (now >> sh & 255u));
                    out |= (unsigned)(x < 0 ? 0 : x) << sh;
                }
                lt->rgb[r][c] = out;
            }
        }
}
// slice at depth z as one 17 x 12 vertex-coloured grid (ONE draw call, as the flat quad; 352 triangles), alpha b8 everywhere
static HRESULT FogLitGrid(void *dev, float w, float h, float z, unsigned char b8, const FogLitT *lt, int i)
{
    static SpVtx q[(FOG_GRID_COLS - 1) * (FOG_GRID_ROWS - 1) * 6];  // (game thread only)
    static const int kC[6] = { 0, 1, 0, 1, 1, 0 }, kR[6] = { 0, 0, 1, 0, 1, 1 };
    int c, r, k, n = 0;
    for (r = 0; r < FOG_GRID_ROWS - 1; ++r)
        for (c = 0; c < FOG_GRID_COLS - 1; ++c)
            for (k = 0; k < 6; ++k) {
                const int cc = c + kC[k], rr = r + kR[k];
                const float x = w * (float)cc / (float)(FOG_GRID_COLS - 1), y = h * (float)rr / (float)(FOG_GRID_ROWS - 1);
                SpVtx *v = &q[n++];
                v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f;
                v->c = (DWORD)b8 << 24 | FogSrcRgb(lt->rgb[rr][cc], i, b8);  // v3.89 FA2: + its rounding offset
                v->u = x / w, v->v = y / h;
            }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), q, sizeof(SpVtx));
}
// the plan's quads over the game's target (its depth): 1 = drawn or skipped harmlessly, 0 = a draw failed
// ---------------------------------------------------------------- v3.84.1 CORE: the curve of this frame (fog_sim.h FogCurve*)
// v3.84 MASK's stencil mask (her box x depth band, FOG_M_CODE, FogMaskFind / FogStencilOk / FogMaskQuad) is retired and its
// code removed: the fog writes and tests no player code; its own use of depth of field's 0xF0 field is the hole guard (code 1)
// only, exactly as before (NOTES_CORE: the stencil table). The slices are only depth-tested.
// g_fogCrv: this frame's curve, read by FogFrameAlphaAt (fogwisp.inc, Item Shine and the scene sprites drawn after the fog).
// Reset to "no fog" at the start of every FogFrame before any early return; set only when the fog's slices are drawn.
// Fix round 2 (Codex p2 P2-1): also reset at the very entry of the frame hook (dof.inc DofFrameC, FogCrvOff, before its early
// returns) and in FogFail; read only in the frame it was published in (g_fogCrvFrame = g_fxFrame, fogsprite_sim.h FogCrvLive).
static FogCurveT g_fogCrv;
static long g_fogCrvFrame = -1L;         // fix round 2: the g_fxFrame g_fogCrv was published in (-1 = FOG_CRV_NONE: none)
static float g_fogAnc;                   // v3.89 FA: the depth the curve counts from (fog_sim.h FogWhereStep; 0 = none yet: at once)
// v3.84.1 SHINE: what the fog leaves of a sprite drawn after it (fogsprite_sim.h; exactly 1 when no fog drew this frame).
// FogSpriteFactor: Item Shine (items.inc SpEmit); FogSceneFactor: the scene pass's sprites round the player (Death Presence,
// After Shock, Echo, Fade In's vortex); FogFrameViewW: a world point's view depth through the matrix DofPlayer built for the
// fog's pw this frame (g_dofM, 0x55BF50 at 0x4EFBCA). items.inc (included earlier) forward-declares FogSpriteFactor.
#include "fogsprite_sim.h"
static void FogCrvOff(void) { g_fogCrv.on = 0, g_fogCrvFrame = FOG_CRV_NONE; }  // fix round 2: no fog for the rest of this frame
static void FogCrvPublish(const FogCurveT *c) { g_fogCrv = *c, g_fogCrvFrame = (long)g_fxFrame; }  // fix round 2: this frame's
static int FogCrvLiveNow(void) { return FogCrvLive(g_fogCrv.on, g_fogCrvFrame, (long)g_fxFrame); }  // fix round 2
static float FogFrameAlphaAt(float w) { return FogCrvLiveNow() ? FogCurveAt(&g_fogCrv, w) : 0.0f; }  // 0 when the fog did not draw this frame
static float FogFrameTop(void) { return FogCrvLiveNow() ? FogCurveCap(&g_fogCrv) : 0.0f; }  // this frame's top x k (0 when no fog drew); for Bloom's guard
// v3.89 FA: every new fog's top is 1, so Item Shine's own mute goes by how much of a room it takes (fog_sim.h FogCurveCover)
static float FogFrameCover(void) { return FogCrvLiveNow() ? FogCurveCover(&g_fogCrv) : 0.0f; }
static float FogSpriteFactor(float w) { return FogShineFactorA(FogFrameAlphaAt(w), FogFrameCover()); }
static float FogSceneFactor(float w) { return FogSceneFactorA(FogFrameAlphaAt(w)); }
static float FogFrameViewW(const float p[3]) { return FogViewW(g_dofM, p); }
// v3.86 LT: what this frame's fog leaves of a light grid lamp at world point pos (foglit_sim.h FogLampT, the continuous curve as Item
// Shine and the scene sprites, x Infrared Vision's falloff). Exactly 1 unless the fog drew this frame (the grid's arm, read here,
// taken by FogGridC after the last lamp), so never in FogDebug, with the fog off, under Memo Sketch or in Room 302's first person.
// Game thread, at most 12 lamps a frame: a matrix product, a square root and one or two exponentials each
static float FogLampTNow(const float *pos)
{
    static float s_V[16];
    static LONG s_vFrame = -1;
    float p[3], len, w, T;
    int fault = 0;
    if (g_fogGridOn != 1 || g_fogLampFault || g_fogGridArm.frame == -1 || g_fogGridArm.frame != (long)g_fxFrame) return 1.0f;
    __try {
        if (s_vFrame != g_fxFrame) memcpy(s_V, (const void *)0xF4E720, sizeof s_V), s_vFrame = g_fxFrame;
        memcpy(p, pos, sizeof p);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fault = 1;
    }
    len = fault ? -1.0f : FogLampLen(s_V, p);
    w = len >= 0.0f ? FogLampW(FogFrameViewW(p), len) : 0.0f;
    T = len >= 0.0f ? FogLampT(FogCrvLiveNow() ? &g_fogCrv : NULL, g_fogIrLampFrame == g_fxFrame ? &g_fogIrLamp : NULL, w) : 1.0f;
    if (len < 0.0f || !_finite(w) || !_finite(T)) {
        g_fogLampFault = 1;
        Log("fog: the light grid's lamps: %s: from now on the glow is dimmed as a whole, not lamp by lamp, for this session",
            fault ? "reading the camera's matrix or a lamp's place faulted" : "a lamp's place or the camera's matrix is not usable");
        return 1.0f;
    }
    FogLampStat(&g_fogLampStat, w, T);
    return T;
}
// her model is drawn (not hidden by the game: 0x55C650's flag, as bodymask.inc; Room 302's first person counts as hidden)
static int FogPlayerShown(void)
{
    const DWORD stage = *(volatile DWORD *)0xFD5A90;
    if (stage == 1 || stage == 0x0A) return 0;
    __try {
        const BYTE *model = *(const BYTE *const volatile *)(0x10A0F20 + 0x1B0);  // her model object (bodymask.inc)
        if ((ULONG_PTR)model >= 0x10000 && (*(const DWORD *)(model + 0xE4) & 4)) return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return 1;
}
// v3.102.0 SC302: Room 302's first-person view is what this picture shows (no fog: D12); its cutscenes from outside are not (fog_sim.h FogR302Step).
// 0x10775C8: gCutscene.noTrackCamera (0x1076CE0 + 0x8E8), set when the game's code, not the scene, moves the camera; 0xFD5AC0 + 30: the eye
static int g_fogR302 = 1;
static int FogR302Now(int room302, int phase)
{
    const int eyes = !room302 || phase != 1 || FogEyesShot(*(volatile short *)0x10775C8 != 0, (const float *)(0xFD5AC0 + 0x30), (const float *)0x10A0F60);
    return g_fogR302 = FogR302Step(g_fogR302, room302, phase, g_fogCutscenes != 0, eyes);
}
// sin of the camera's pitch from the game's view matrix 0xF4E720 (fog_sim.h FogCamAngles; a fault or no usable matrix: 0, level)
static float FogSinPitchNow(void)
{
    float V[16], yaw = 0.0f, pitch = 0.0f;
    int ys = 1;
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0.0f;
    }
    return FogCamAngles(V, &yaw, &pitch, &ys) ? sinf(pitch) : 0.0f;
}
// v3.89 FA: whom the curve counts from this frame (fog_sim.h FogFromWho; FOGP_SELF: the camera stands at her eyes)
static int FogWhoNow(int playerOk, float pw)
{
    float V[16], feet[3], d = -1.0f, eh = 0.0f;
    const int shown = FogPlayerShown();
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
        memcpy(feet, (const void *)0x10A0F60, sizeof feet);
        FogEyeFrom(V, feet, &d, &eh);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        d = -1.0f;
    }
    return FogFromWho(playerOk, pw, shown, d, eh);
}
// v3.89 FA: how much fog the rows ask for (dof.inc, fxrows.inc): the one place; everything drawn, dimmed or shown in a preview uses it
static FogWeightT FogWeightNow(void)
{
    FogWeightT w = FogWeightPick(FogRowGet(1));  // v3.89 FB: Fog Density; the ceiling of a light fog of v3.88 and earlier: only Custom's
    if (FogRowGet(0) == FTY_CUSTOM) w.ceil = FogCeilFrom((int)g_fogCeil);
    return w;
}
static float g_fogTyWind[2][2];          // v3.89 FB: how far the types' noise has drifted (in play; it stands in the pause)
static float g_fogTyBreath;              // ... Rust Haze's breath
static float g_fogTyLayer = 1.0f;        // ... how much of Low Mist's layer there is: 0 where no floor is known (then an even light mist)
static float g_fogTyLayerWas = -1.0f;
static FogFleckMoveT g_fogFleckMv;       // ... the flakes / embers
// v3.89 FB: what the rows ask for: the Custom fog of the old rows or a fog type (fogtype_sim.h). stage: the world (FogWorldRgb); breath,
// layer: a type's moving parts (a preview: 0.25, 1). The one place that decides it: play (FogFrame), the pages' preview and Bloom's guard
static void FogLookNow(unsigned stage, int spec, float breath, float layer, FogLookT *l)
{
    const FogWeightT wt = FogWeightNow();
    float k;
    if (FogTyOn(FogRowGet(0))) FogLookType(FogRowGet(0), wt.level, (int)g_fogRow[2], stage, spec, breath, layer, l);
    else FogLookCustom(&wt, FxrFogStyle() == FXR_STYLE_COMPLEX && !g_fogCplxOff, FogColour((int)g_fogCol, stage, spec, &k), (int)g_fogGround, FogRowGet(3), (int)g_fogWisps, l);
}
// v3.89 FB: the rows as one number, 0 .. 2^23 - 1 (Bloom's guard and the paused picture ask whether they changed)
static int FogKeyNow(void)
{
    return FogRowGet(0) | FogRowGet(1) << 4 | FogRowGet(2) << 6 | FogRowGet(3) << 10 | (FxrFogStyle() == FXR_STYLE_COMPLEX && !g_fogCplxOff) << 12 |
           ((int)g_fogGround & 3) << 13 | ((int)g_fogWisps & 3) << 15 | ((int)g_fogCeil / 25 & 3) << 17 | (int)g_fogCutscenes << 19;
}
static unsigned FogTyMean(const FogLookT *l) { return FogTyMix(l->nearRgb, l->farRgb, 0.5f); }
static unsigned FogRgbNow(unsigned stage)  // the fog's colour under no special filter, half way in
{
    FogLookT l;
    FogLookNow(stage, FOGX_NONE, 0.25f, 1.0f, &l);
    return FogTyMean(&l);
}
// v3.89 FB: an item's shine: the floor's layer hides it too (Low Mist, Ground Fog), not only the distance
static FogGroundT g_fogCrvGr;            // this frame's layer ...
static float g_fogCrvGrAt[3];            // ... round her feet
static LONG g_fogCrvGrFrame = -1;        // ... and its g_fxFrame
static float FogItemFactor(const float p[3], float w)
{
    float k = FogSpriteFactor(w);
    if (g_fogCrvGrFrame == g_fxFrame && FogFrameAlphaAt(w) > 0.0f && g_fogCrvGr.fl.H > 1.0f) {
        const float dx = p[0] - g_fogCrvGrAt[0], dz = p[2] - g_fogCrvGrAt[2], dy = g_fogCrvGr.floorY - g_fogCrvGrAt[1];  // v3.91 STAIRS: + dy (0 on the floor), as FogRayMake
        const float tot = g_fogCrvGr.fl.at0 + (g_fogCrvGr.fl.far_ - g_fogCrvGr.fl.at0) * FogEaseT(sqrtf(dx * dx + dz * dz + dy * dy) / (g_fogCrvGr.fl.reachM * FOG_METRE));
        float a = g_fogCrvGr.fld ? FogFieldItem(&g_fogCrvGr, p, g_fogCrvGrAt, w) : FogFloorHide(&g_fogCrvGr.fl, FogFloorNearS(&g_fogCrvGr, tot, w, FogLowSpan(&g_fogCrvGr)), (g_fogCrvGr.floorY - p[1]) * g_fogCrvGr.up);
        a *= FogLowOut(&g_fogCrvGr, (g_fogCrvGr.floorY - g_fogCrvGr.c) * g_fogCrvGr.up, (p[1] - g_fogCrvGr.c) * g_fogCrvGr.up / w);
        if (g_fogCrvGr.bR > 0.0f) a *= 1.0f - g_fogCrvGr.bR * (1.0f - FogEaseT(w / g_fogCrvGr.wr));  // v3.91 MIST: as FogRayPoint
        k *= 1.0f - a;
    }
    return k;
}
// v3.91 STAIRS: the floor the layer lies on (fogfloor_sim.h), one step a drawn frame for FogGroundFrame, FogWaveFrame and the kept pause
// picture. The room's floors are read once a room from its collision file (0x12F6D70, set by 0x561A20), 1 to 2 ms
#include "fogfloor_sim.h"
static int DrkRoomStands(void);  // dark.inc
static FflRoom g_fogFlr;
static FflState g_fogFlrSt;
static FflField g_fogFfd;                // v3.91.2 MISTW: where in the room the mist lies (once a room)
static FfvGrid g_fogFfv;                 // v3.93.1 MIST: what of the room is drawn, over the same map (read once a room, with the floors)
static FflField g_fogFfdV;               // v3.91.2 JOIN: ... and in front of the void (FflField.out; ok only in the rooms of kFogSky in a void; under the open sky one map serves both)
static int FogFloorEven(void) { return g_fogFlr.ok && g_fogFlrSt.zone >= 0 && g_fogFlr.zone[g_fogFlrSt.zone].even; }
static LONG g_fogFlrFrame = -1;          // the g_fxFrame of the last step
static int g_fogFlrOff, g_fogFlrBad;     // reading the collision faulted for the third time (v3.91.1): her feet, calmly, for the session
// v3.93.1 MIST: the room's drawn floors, from its model and its extra one (0xFD6C50's two records, as dark.inc DrkModel). A fault: the collision file alone
static void FogFloorSeen(void)
{
    static volatile LONG s_q;
    LARGE_INTEGER a, b;
    QueryPerformanceCounter(&a);
    __try {
        FfvBuild(&g_fogFfv, &g_fogFlr, *(const unsigned char *const *)0xFD6C5C, *(const unsigned char *const *)0xFD6C70);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogFfv.ok = 0;
    }
    QueryPerformanceCounter(&b);
    if (LogQuota(&s_q, 60))
        LogV("fog: the room's drawn floors: %s, %d level triangle(s), %d place(s), %.1f ms", g_fogFfv.ok > 0 ? "read" : "not known (the collision file alone)", g_fogFfv.tris,
             g_fogFfv.n, g_dofQf.QuadPart ? 1e3 * (double)(b.QuadPart - a.QuadPart) / (double)g_dofQf.QuadPart : 0.0);
}
static void FogFloorStep(const float feet[3])
{
    static DWORD s_room, s_coll, s_sig[12];
    static int s_rf, s_phase;
    static LONGLONG s_t;
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF), coll = *(volatile DWORD *)0x12F6D70;
    const int rf = *(volatile int *)0xFD6C80, phase = *(volatile int *)0xFD5C20;  // (frames in this room: it starts again at a door and a load)
    DWORD sig[12] = { 0 };
    LARGE_INTEGER t;
    int cut, stands = 0, fades = g_fogFlrSt.fades;
    float dt;
    if (g_fogFlrFrame == g_fxFrame) return;
    g_fogFlrFrame = g_fxFrame;
    QueryPerformanceCounter(&t);
    dt = s_t && g_dofQf.QuadPart ? (float)((double)(t.QuadPart - s_t) / (double)g_dofQf.QuadPart) : 1.0f, s_t = t.QuadPart;
    __try {
        stands = DrkRoomStands();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        stands = 0;
    }
    if (!stands) s_room = ~room, g_fogFlr.ok = g_fogFfd.ok = g_fogFfdV.ok = 0;  // v3.91.1: the next room is being read in: its floors are read once it stands, not half of them
    if (stands && coll && !g_fogFlrOff) {
        __try {
            memcpy(sig, (const void *)(size_t)coll, sizeof sig);  // (its head and the room's box: another file at the same address)
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            memset(sig, 0, sizeof sig);
        }
    }
    cut = room != s_room || coll != s_coll || rf < s_rf || memcmp(sig, s_sig, sizeof sig);
    if (cut && stands) {
        static volatile LONG s_q;
        s_room = room, s_coll = coll, memcpy(s_sig, sig, sizeof sig), g_fogFlr.ok = g_fogFfd.ok = g_fogFfdV.ok = 0;
        if (sig[0]) {
            __try {
                const FogSkyT *const sky = FogSkyOf(room >> 16, room & 0xFFFF);  // v3.91.2 JOIN
                g_fogFfd.out = sky && sky->w0 < sky->w1, g_fogFfd.vis = g_fogFfdV.vis = &g_fogFfv, g_fogFfv.ok = 0;
                if (FflBuild(&g_fogFlr, (const unsigned char *)(size_t)coll, 0)) FogFloorSeen(), FfdBuild(&g_fogFfd, &g_fogFlr, (const unsigned char *)(size_t)coll, 0);  // v3.91.2 MISTW: + the map
                if (g_fogFfd.ok && sky && !g_fogFfd.out) g_fogFfdV.out = 2, FfdBuild(&g_fogFfdV, &g_fogFlr, (const unsigned char *)(size_t)coll, 0);  // v3.91.2 JOIN
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                g_fogFlr.ok = g_fogFfd.ok = g_fogFfdV.ok = 0, g_fogFlrOff = ++g_fogFlrBad >= 3;
                Log("fog: the room's floors could not be read (a fault): the fog on the floor follows her feet %s", g_fogFlrOff ? "for this session" : "in this room");
            }
        }
        if (LogQuota(&s_q, 60)) {
            const int z = FflZoneAt(&g_fogFlr, feet);
            const FflZone *f = z >= 0 ? &g_fogFlr.zone[z] : NULL;
            LogV("fog: stage %lX room %lX: floors: %d polygon(s), %d zone(s); hers: %s, %d real floor(s), the lowest at %.0f, the highest at %.0f (her feet %.0f)",
                 room >> 16, room & 0xFFFF, g_fogFlr.polys, g_fogFlr.nZone, !f ? "not known" : !f->n ? "open ground" : f->even ? "one level floor" : "floors with steps",
                 f ? f->n : 0, f && f->n ? f->y[0] : 0.0f, f && f->n ? f->y[f->n - 1] : 0.0f, feet[1]);
            LogV("fog: the fog on the floors: %s: %d layer(s) from %.0f to %.0f%s, %d stair cell(s) with none", g_fogFfd.ok ? "a map of the room" : "no map, her own floor",
                 g_fogFfd.ok ? g_fogFfd.n : 0, g_fogFfd.ok && g_fogFfd.n ? g_fogFfd.L[0].y : 0.0f, g_fogFfd.ok && g_fogFfd.n ? g_fogFfd.L[g_fogFfd.n - 1].y : 0.0f,
                 g_fogFfd.ok && g_fogFfd.n && g_fogFfd.L[g_fogFfd.n - 1].ground ? " (the ground)" : "", g_fogFfd.ok ? g_fogFfd.stairs : 0);  // v3.91.2 MISTW
        }
    }
    cut |= phase == 1 || s_phase == 1 || rf < 15;  // (a cut-scene places her as it likes; her position is stale in a room's first frames)
    s_rf = rf, s_phase = phase;
    FflStep(&g_fogFlrSt, &g_fogFlr, feet, cut, dt);
    if (g_fogFlrSt.fades != fades) {
        static volatile LONG s_q2;
        if (LogQuota(&s_q2, 40)) LogV("fog: the fog on the floor changes overhead to %s at %.0f (her feet %.0f)", g_fogFlrSt.at < 0 ? "open ground" : "the floor", g_fogFlrSt.y, feet[1]);
    }
}
// v3.89 FA2: the wavering front (fog_sim.h FogWaveSetup) from the camera's matrices and her feet (0x10A0F60). gr: Ground Fog's frame (it
// takes the waver too), NULL: g becomes a frame with no layer, only the screen's mapping. Returns what FogDraw bends its slices by (NULL:
// unusable matrices: even slices). g_fogWave: the drift; it moves only in frames that draw, so it stands in the pause
static float g_fogWave[3];
static int g_fogWaveOff;                 // reading the matrices faulted: even slices for the session
static FogGroundT *FogWaveFrame(FogGroundT *gr, FogGroundT *g, const FogLookT *lk, const FogCurveT *crv, int playerOk, float pw, int spec, float dt, const Viewport8 *vp)
{
    float V[16], P[16], feet[3];
    FogWaveT wv;
    if (g_fogWaveOff || vp->w < 16 || vp->h < 16) return gr;
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
        memcpy(P, (const void *)0xF4E760, sizeof P);
        memcpy(feet, (const void *)0x10A0F60, sizeof feet);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogWaveOff = 1;
        Log("fog: the front stays even for this session: reading the camera's matrices / her position faulted");
        return gr;
    }
    if (playerOk) FogFloorStep(feet);  // v3.91 STAIRS
    FogWaveStep(g_fogWave, lk->wind, spec, dt);
    if (!FogWaveSetup(V, P, playerOk ? feet : NULL, crv, lk->weight.level, g_fogWave, &wv)) {
        static volatile LONG s_q;
        if (crv->on && LogQuota(&s_q, 5)) LogV("fog: the camera's matrices are not usable: an even front (frame %ld)", g_fxFrame);
        return gr;
    }
    if (!gr) {
        gr = g;  // (her floor's plane alone, for the layers' soft ends on it; not usable: the screen's mapping alone)
        if (!playerOk || !FogGroundSetup(FOG_GR_LOW, V, P, feet, pw, 0, 0.0f, g)) FogGroundNone(g, P, wv.hx);
        else FogGroundPlace(g, g_fogFlrSt.y, g_fogFlrSt.k, g_fogFlrSt.above);  // v3.91 STAIRS
        g->level = FOG_GR_OFF, g->fl = kFogFloor[FOG_GR_OFF];
        g->vx = (float)vp->x, g->vy = (float)vp->y, g->vw = (float)vp->w, g->vh = (float)vp->h;
    }
    gr->wv = wv, gr->upK = lk->up, gr->upW = crv->b + crv->L + crv->wOff;  // v3.89 FB: + thicker overhead
    if (gr->fd > 0.0f && gr->upK > 1.0f) gr->upK = 1.0f + (gr->upK - 1.0f) * (1.0f - gr->fd);  // v3.91 STAIRS
    return gr;
}
// a slice's stencil test (fog_sim.h FogSliceTest; v3.84.1 CORE: only FOGT_NONE / FOGT_HOLES are ever asked: no player code)
static void FogDrawStates(void *dev)  // (v3.93.1 MIST: out of FogDraw, which sets them twice)
{
    DofFlatStates(dev);                           // FxBase (no stencil, no fog, no alpha test), stage 0 = the diffuse colour
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);      // RGB (the back buffer's alpha untouched)
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);      // SH4's depth runs backwards: the quad passes where the scene lies beyond it
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
    DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
}
static void FogSliceStencil(void *dev, int t)
{
    DofRs(dev, 52 /*STENCILENABLE*/, t != FOGT_NONE);
    if (t == FOGT_NONE) return;
    DofRs(dev, 56 /*STENCILFUNC*/, t == FOGT_BOTH || t == FOGT_VOID ? 3 /*EQUAL*/ : 6 /*NOTEQUAL*/);
    DofRs(dev, 57 /*STENCILREF*/, t == FOGT_BOTH ? 0 : (t == FOGT_PLAYER ? FOG_M_CODE : DOF_HF_M1) << DOF_STENCIL_SHIFT);
    DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);
    DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
}
// v3.84 CPLX: Ground Fog's per-frame setup (fog_sim.h FogGroundSetup) from the camera's matrices and her feet (0x10A0F60), checked
// against depth of field's view depth of her feet (pw) and, when they are on screen, where DofPlayer drew them (fig[0]). The
// screen check is kept once passed (her feet are often off screen in a close camera); a disagreement turns it off until the
// next pass. 1 = g is usable this frame; 0 = draw as Ground Fog Off (the reason logged when it changes)
static int g_fogGrVer = -1;              // her feet's screen check: -1 not seen yet, 1 passed, 0 failed
static int g_fogGrWhyWas = -1;           // the last state logged
static int g_fogGrOff;                   // reading the matrices / her position faulted: off for the session
static int FogGroundFrame(FogGroundT *g, const FogLookT *lk, float pw, int playerOk, const float fig[2][2], int figOk, const Viewport8 *vp)
{
    float V[16], P[16], feet[3];
    int r, use;
    if (lk->ground <= FOG_GR_OFF || lk->ground >= FOG_GR_N || g_fogGrOff || !playerOk || !(pw > 0.0f) || vp->w < 16 || vp->h < 16)
        return 0;
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
        memcpy(P, (const void *)0xF4E760, sizeof P);
        memcpy(feet, (const void *)0x10A0F60, sizeof feet);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogGrOff = 1;
        Log("fog: Ground Fog off for this session: reading the camera's matrices / her position faulted (the fog draws as Ground Fog Off)");
        return 0;
    }
    r = FogGroundSetup(lk->ground, V, P, feet, pw, figOk, figOk ? (fig[0][1] - (float)vp->y) / (float)vp->h : 0.0f, g);
    if (r == 2) g_fogGrVer = 1;
    else if (r == 3) g_fogGrVer = 0;
    use = r == 2 || (r == 1 && g_fogGrVer == 1);
    if (use) FogFloorStep(feet), FogGroundPlace(g, g_fogFlrSt.y, g_fogFlrSt.k, g_fogFlrSt.above);  // v3.91 STAIRS: checked with her feet, laid on its own floor
    if (use) FogGroundField(g, &g_fogFfd, FogFloorEven()), g->fldV = !g->fld ? NULL : g_fogFfdV.ok ? &g_fogFfdV : g_fogFfd.out ? &g_fogFfd : NULL;  // v3.91.2 MISTW: every floor of the room has its own
    if (use) g->vx = (float)vp->x, g->vy = (float)vp->y, g->vw = (float)vp->w, g->vh = (float)vp->h, FogGroundFloor(g, &lk->floor);  // v3.89 FA
    if (use) g_fogCrvGr = *g, memcpy(g_fogCrvGrAt, feet, sizeof feet), g_fogCrvGrFrame = g_fxFrame;  // v3.89 FB (FogItemFactor)
    if (r != g_fogGrWhyWas) {
        static const char *const kW[4] = { "off this frame: the camera's matrices do not match depth of field's view depth of her feet",
            "her feet are off screen (drawn if they matched before)", "drawn (the matrices match her feet's depth and place)",
            "off: the matrices put her feet elsewhere on the screen than depth of field does" };
        static volatile LONG s_q;
        if (LogQuota(&s_q, 40)) LogV("fog: Ground Fog %s: %s%s", kFogGrName[lk->ground], kW[r & 3], r == 1 && g_fogGrVer != 1 ? " (not yet: off)" : "");
        g_fogGrWhyWas = r;
    }
    return use;
}
// v3.89 FA: slice i of the fog bent over the floor (fog_sim.h FogSheetMake): the screen grid's rows from s->r0[i] down with each
// vertex at its own depth, one flat quad above them (with Scatter: the grid's rows too, for the lamps' colours). ONE draw call, as
// before. cf: the noise strips' two texture coordinate sets (FVF 0x444 under FogCplxStates); NULL: a flat colour (FVF 0x144)
static HRESULT FogSheetDraw(void *dev, float h, const FogGroundT *g, const FogSheetT *s, int i, int n, float p22, float p32, unsigned char b8,
                            unsigned rgb, unsigned lrgb[FOG_SH_R][FOG_SH_C], const FogCplxFrameT *cf)
{
    static union { FxVtx4 n[(FOG_SH_R - 1) * (2 * FOG_SH_C + 2)]; SpVtx f[(FOG_SH_R - 1) * (2 * FOG_SH_C + 2)]; } q;  // (game thread only)
    const float rep0 = cf ? FogCplxRep(i, n, 0) : 0.0f, rep1 = cf ? FogCplxRep(i, n, 1) : 0.0f;
    const int top = lrgb && !s->mist ? 0 : s->r0[i];
    const int so = FogSrcOff(i, b8);
    const unsigned flat = FogSrcAdd(rgb, so);
    int r, c, e, m = 0;
    for (r = s->mist ? top : top ? -1 : 0; r < s->nr - 1;  // (v3.90 FOG: Low Mist's slice begins at row top)
         r = r < 0 ? top : r + 1) {
        const int ra = r < 0 ? 0 : r, rb = r < 0 ? top : r + 1, step = r < 0 ? s->nc - 1 : 1;  // (r -1: the quad above the bent rows)
        for (c = 0; c < s->nc; c += step)
            for (e = 0; e < 2; ++e) {
                const int rr = e ? rb : ra, twice = (!c && !e && m) || (c == s->nc - 1 && e);  // (the first and the last again: the joins)
                const float x = g->vx + s->xf[c] * g->vw, y = g->vy + s->yf[rr] * g->vh, z = FogSliceZ(s->iw[i][rr][c], p22, p32);
                const int al = (int)((s->mist ? 1.0f : (float)b8) * s->k[i][rr][c] + 0.5f);  // v3.90 FOG: Low Mist: each vertex its own alpha ...
                const unsigned mc = s->mist ? FogSrcAdd(lrgb ? lrgb[rr][c] : rgb, FogSrcOff(i, (unsigned char)al)) : 0u;  // ... and its rounding offset
                const DWORD col = (DWORD)al << 24 | (s->mist ? mc : lrgb ? FogSrcAdd(lrgb[rr][c], so) : flat);
                int k;
                for (k = 0; k <= twice; ++k, ++m) {
                    if (cf && cf->ty) {  // v3.89 FB: the noise fixed in the world: straight across the sheet, so with the true 1 / w
                        const float iw = s->iw[i][rr][c], wv = 1.0f / iw, xr = (2.0f * s->xf[c] - 1.0f) / g->p0, yr = (1.0f - 2.0f * s->yf[rr]) / g->p5;
                        FxVtx4 *const v = &q.n[m];
                        int st, ax;
                        v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = iw, v->c = col;
                        for (st = 0; st < 2; ++st)
                            for (ax = 0; ax < 2; ++ax) v->t[st][ax] = cf->ty->o[st][ax] + wv * (xr * cf->ty->x[st][ax] + yr * cf->ty->y[st][ax] + cf->ty->z[st][ax]);
                        v->t[2][0] = v->t[2][1] = v->t[3][0] = v->t[3][1] = 0.0f;
                    } else if (cf) {
                        FxVtx4 *const v = &q.n[m];
                        v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f, v->c = col;
                        v->t[0][0] = x / h * rep0 + cf->off[i][0][0], v->t[0][1] = y / h * rep0 + cf->off[i][0][1];
                        v->t[1][0] = x / h * rep1 + cf->off[i][1][0], v->t[1][1] = y / h * rep1 + cf->off[i][1][1];
                        v->t[2][0] = v->t[2][1] = v->t[3][0] = v->t[3][1] = 0.0f;
                    } else {
                        SpVtx *const v = &q.f[m];
                        v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f, v->c = col, v->u = v->v = 0.0f;
                    }
                }
            }
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, (UINT)(m - 2), &q, cf ? sizeof(FxVtx4) : sizeof(SpVtx));
}
// v3.89 FA: Scatter's lit colour at each of the sheets' vertices (straight between the 17 x 12 points, as FogLitGrid's triangles)
static void FogSheetLit(const FogLitT *lt, const FogGroundT *g, const FogSheetT *s, float w, float h, unsigned out[FOG_SH_R][FOG_SH_C])
{
    int r, c, sh;
    for (r = 0; r < s->nr; ++r)
        for (c = 0; c < s->nc; ++c) {
            const float x = FogSprSat((g->vx + s->xf[c] * g->vw) / w) * (float)(FOG_GRID_COLS - 1);
            const float y = FogSprSat((g->vy + s->yf[r] * g->vh) / h) * (float)(FOG_GRID_ROWS - 1);
            const int cx = x < (float)(FOG_GRID_COLS - 2) ? (int)x : FOG_GRID_COLS - 2, cy = y < (float)(FOG_GRID_ROWS - 2) ? (int)y : FOG_GRID_ROWS - 2;
            const float fx = x - (float)cx, fy = y - (float)cy;
            out[r][c] = 0;
            for (sh = 0; sh <= 16; sh += 8) {
                const float a = (float)(lt->rgb[cy][cx] >> sh & 255u), b = (float)(lt->rgb[cy][cx + 1] >> sh & 255u);
                const float d = (float)(lt->rgb[cy + 1][cx] >> sh & 255u), e = (float)(lt->rgb[cy + 1][cx + 1] >> sh & 255u);
                out[r][c] |= (unsigned)((a + (b - a) * fx) * (1.0f - fy) + (d + (e - d) * fx) * fy + 0.5f) << sh;
            }
        }
}
// v3.89 FB: one slice's lit colours between the nearest slice's (a) and the farthest's (b), brighter by gain (a noisy slice of a fog type)
static void FogSheetMix(const FogSheetT *s, unsigned a[FOG_SH_R][FOG_SH_C], unsigned b[FOG_SH_R][FOG_SH_C], float t, float gain, unsigned out[FOG_SH_R][FOG_SH_C])
{
    int r, c;
    for (r = 0; r < s->nr; ++r)
        for (c = 0; c < s->nc; ++c) {
            const unsigned m = FogTyMix(a[r][c], b[r][c], t);
            out[r][c] = gain == 1.0f ? m : FogTyScale(m, gain);
        }
}
// v3.84 FIX1 (F4): a Complex slice with Scatter's lamp term: the noise strip laid on the light grid's 17 x 12 vertices (the
// same form as FogLitGrid: ONE TRIANGLELIST DrawPrimitiveUP a slice, 352 triangles; FxVtx4 with the noise coordinates as
// FogCplxStrip, under FogCplxStates' VS 0x444 / stages). Vertex colour = the lit colour of its grid point (FogLitBuild, sampled at
// the vertex's own screen position: the vertices ARE the grid points), alpha = Complex's band (FogCplxBand on the grid's 11 bands
// instead of the strip's FOG_CPLX_ROWS)
static HRESULT FogCplxLitGrid(void *dev, float w, float h, float z, unsigned char b8, const FogLitT *lt, const FogCplxFrameT *cf, int i,
                              int n)
{
    static FxVtx4 q[(FOG_GRID_COLS - 1) * (FOG_GRID_ROWS - 1) * 6];  // (game thread only)
    static const int kC[6] = { 0, 1, 0, 1, 1, 0 }, kR[6] = { 0, 0, 1, 0, 1, 1 };
    const float rep0 = FogCplxRep(i, n, 0), rep1 = FogCplxRep(i, n, 1);
    int c, r, k, m = 0;
    for (r = 0; r < FOG_GRID_ROWS - 1; ++r)
        for (c = 0; c < FOG_GRID_COLS - 1; ++c)
            for (k = 0; k < 6; ++k) {
                const int cc = c + kC[k], rr = r + kR[k];
                const float xf = (float)cc / (float)(FOG_GRID_COLS - 1), yf = (float)rr / (float)(FOG_GRID_ROWS - 1);
                const float x = w * xf, y = h * yf;
                const unsigned char a = FogCplxVtxA(b8, FogCplxBand(yf, cf->yh, cf->gs));
                FxVtx4 *v = &q[m++];
                v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f;
                v->c = (DWORD)a << 24 | FogSrcRgb(lt->rgb[rr][cc], i, a);  // v3.89 FA2: + its rounding offset
                v->t[0][0] = x / h * rep0 + cf->off[i][0][0], v->t[0][1] = yf * rep0 + cf->off[i][0][1];
                v->t[1][0] = x / h * rep1 + cf->off[i][1][0], v->t[1][1] = yf * rep1 + cf->off[i][1][1];
                v->t[2][0] = v->t[2][1] = v->t[3][0] = v->t[3][1] = 0.0f;
            }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(m / 3), q, sizeof(FxVtx4));
}
// v3.81 F1: + lamp (Infrared Vision's black falloff, NULL: none), drawn after the fog's slices with the same states; + guard
// (dof_sim.h DofFogHoleGuard): the pixels with no scene depth are marked in depth of field's top stencil bits first (the fill's
// own mark quad, DOF_HF_M1) and every slice tests NOTEQUAL that mark, so a closed room's unfilled walls stay unfogged instead
// of one flat sheet; the bits are cleared again (DofStDisarm; the restore and the fault handler clean them too). No Scatter
// in a guarded frame (its blur would glow over the unfogged holes)
// v3.81 F2: + cf (Complex Fog's frame, NULL: Simple): the fog's slices become noise strips (FogCplxStrip, the same count, the
// same depths and alphas at most; the guard and the lamp as before; the lamp stays flat black)
// v3.84 MASK: + plN (the plan without her mask: v3.83's), mk (her mask's box and depths, NULL: none this frame; pl is then plN),
// pw (her view depth), holeW (fog_sim.h FogHoleW: the depth the no-depth pixels fog to; 0 = v3.81's guard, FOG_HOLE_ALL = no
// hole mark, as v3.83); *maskUsed = her mark went in (0 with mk: no 8-bit stencil or a failed mark: plN drawn, fail closed).
// Both marks share depth of field's field (DOF_STENCIL_MASK, cleared first): holes DOF_HF_M1, her FOG_M_CODE; each slice
// tests what fog_sim.h FogSliceTest says (the game's low stencil bits are never touched: mask 0xF0)
// v3.84 GRID: + lit (Scatter's lamp-lit fog, NULL: flat): the fog's flat slices become FogLitGrid's 17 x 12 vertex-coloured
// grids (the same draw calls, the same stencil test per slice); Infrared Vision's lamp stays as it was (v3.84 FIX1 F4: Complex
// strips with Scatter become FogCplxLitGrid: the strip on the same 17 x 12 lit vertices).
// v3.81 F2's Scatter glow over depth of field's blur chain is gone from the fog (the chain stays depth of field's)
// v3.89 FA: + gr (Ground Fog's frame, NULL: Off, or not usable this frame, or FogDebug): the fog's slices (not the lamp) are bent over
// her floor (fog_sim.h FogSheetMake, FogSheetDraw; lit ones take Scatter's colours at the same vertices, FogSheetLit; one draw each).
// The slices go from the farthest to the nearest: the opaque closing slice first, over the sky too.
// v3.84 MERGE: every slice keeps MASK's stencil test. + wsp: the wisps (fogwisp.inc FogWispDraw) drawn after the slices, BEFORE the field is
// cleared, so they can test her code (only when her mark went in this frame)
// v3.84.1 CORE: her mask retired (no plN / mk / maskUsed): every slice tests only the hole mark (FogSliceTest with mask 0, exactly
// the hole guard as before); the field is touched only when the hole mark goes in (as v3.83 / v3.84 with no mask)
// v3.89 FA: the slices are drawn FAR TO NEAR: the closing slice first (opaque in play: what is behind it is gone at once, with no
// rounding left over), so a far thing's light never survives 35 thin layers of 8 bits. The closing slice is never noisy; a noise
// slice draws with n8 (the noise's mean divided out). gr: the slices are bent over her floor (FogSheetDraw). lk: colours per slice.
// A slice beyond the far plane is drawn (FogSliceZ: the sky). FogDebug keeps near to far (each pixel shows its farthest slice)
static int FogDraw(void *dev, const FogPlanT *pl, const FogCurveT *crv, const FogLookT *lk, FogLitT *lit, const FogPlanT *lamp, float holeW, float pw,
                   const FogCplxFrameT *cf, const FogGroundT *gr, int wsp, int *quads, int *litQuads)
{
    static FogSheetT s_sh;  // (game thread only)
    static FogGroundT s_grV;
    static unsigned s_shRgb[FOG_SH_R][FOG_SH_C], s_shFar[FOG_SH_R][FOG_SH_C], s_shMix[FOG_SH_R][FOG_SH_C];
    const int ty = lk->type && gr && !g_fogDbg, two = ty && lit;  // v3.89 FB: a fog type: a colour and a brightness for every slice
    int j, litNew = 1;
    FxSurfDesc8 d;
    float p22, p32, w, h, zh = 0.0f;
    const int end = g_fogEnd.w1 > 0.0f && pl && pl->n > 0 && !g_fogDbg;  // v3.91.2 EDGE
    int i, ok = 1, pass, holes = holeW < FOG_HOLE_ALL || end, st8 = 0, cur, part = 0, parts = 1;
    *quads = *litQuads = 0;
    __try {
        p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 1;
    }
    if (!DofCtxSave(dev, &g_dofCtx, 0)) return 1;  // a failed query: skipped (nothing changed yet)
    if (!g_dofCtx.rt || !g_dofCtx.ds || FAILED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)) || d.w < 64 || d.h < 64) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("fog", "no target or depth-stencil surface at 004EFBCA (frame %ld): not drawn", g_fxFrame);
        DofCtxRestore(dev);
        return 1;
    }
    w = (float)d.w, h = (float)d.h;
    if (holes) {  // v3.81 F1: only on a depth-stencil with 8 stencil bits (or a format not known here: tried, as depth of field)
        FxSurfDesc8 zd;
        memset(&zd, 0, sizeof zd);
        zh = DofDepthAt(DOF_HOLE_W, p22, p32);
        st8 = SUCCEEDED(((FxGetDesc_t)VT(g_dofCtx.ds, 8))(g_dofCtx.ds, &zd)) && DofStencil8(zd.fmt) != 0;
        if (!st8 || !(zh > 0.0f && zh < 1.0f)) holes = 0;
    }
    if (holes) {
        DofStArm(&g_dofCtx.sv.vp, w, h, -1e9f, 1e9f);  // DF343-001: cleaned below, by DofCtxRestore and by the fault handler
        if (!DofStencilClean(dev, w, h, -1e9f, 1e9f) ||
            !DofHfMarkQuad(dev, w, h, zh, 8 /*ALWAYS*/, DOF_HF_M1, 3 /*REPLACE*/, 1 /*KEEP*/)) {  // M1 = no scene depth
            static volatile LONG s_q;
            if (LogQuota(&s_q, 3)) LogAnomaly("fog", "the holes' stencil mark failed: this frame not drawn (frame %ld)", g_fxFrame);
            DofCtxRestore(dev);
            return 1;
        }
    }
    FogDrawStates(dev);
    if (end && holes) {  // v3.91.2 EDGE: under the fog: what lies far off goes over to the sky's colour; in the Darkness the sky sinks as the fogs do
        const unsigned c = g_fogEnd.rgb;
        const float dk = g_fogEnd.dark;
        const DWORD far_ = (DWORD)((float)(c >> 16 & 255u) * dk + 0.5f) << 16 | (DWORD)((float)(c >> 8 & 255u) * dk + 0.5f) << 8 | (DWORD)((float)(c & 255u) * dk + 0.5f);
        const DWORD dim = (DWORD)(255.0f * (1.0f - dk) * g_fogEnd.k + 0.5f);
        FogSliceStencil(dev, FOGT_HOLES);
        for (i = 0; i < FOG_END_N && ok && g_fogEnd.w0 < g_fogEnd.w1; ++i) {  // (w0 = w1: a room in a void: nothing fades)
            unsigned char b8;
            const float z = DofDepthAt(FogEndLayer(i, &b8), p22, p32);
            if (b8 && z > 0.0f && z < 1.0f) ok = SUCCEEDED(DofQuadZ(dev, w, h, z, (DWORD)b8 << 24 | FogSrcRgb(far_, i, b8), -1e9f, 1e9f));
        }
        if (dim && (c & 0xFFFFFFu) && ok && !g_fogEnd.sunk) {  // v3.91.3 SKY: (dimmed before the room was drawn: not twice, and the dust in the air stays)
            DofRs(dev, 56 /*STENCILFUNC*/, 3 /*EQUAL*/);
            ok = SUCCEEDED(DofQuadZ(dev, w, h, FOG_Z_SKY, dim << 24, -1e9f, 1e9f));
        }
        if (g_fogEnd.air > 0.0f && g_fogEnd.w0 < g_fogEnd.w1 && ok) {  // v3.93.1 MIST: the same sky everywhere (fog_sim.h g_fogEnd)
            const float a = g_fogEnd.air * g_fogEnd.k;
            const DWORD n = (DWORD)((float)FOG_END_AIR * (2.0f - dk) * a + 0.5f);  // (in the Darkness the motes keep more of their light than the sky)
            const DWORD least = (DWORD)((float)(far_ >> 16 & 255u) * a) << 16 | (DWORD)((float)(far_ >> 8 & 255u) * a) << 8 | (DWORD)((float)(far_ & 255u) * a);  // (alpha 0: a device without MAX draws nothing)
            DofRs(dev, 56 /*STENCILFUNC*/, 3 /*EQUAL*/);
            DofRs(dev, 171 /*BLENDOP*/, 3 /*REVSUBTRACT*/), DofRs(dev, 20 /*DESTBLEND*/, 2 /*ONE*/);
            if (n) ok = SUCCEEDED(DofQuadZ(dev, w, h, FOG_Z_SKY, n << 24 | 0xFFFFFFu, -1e9f, 1e9f));
            DofRs(dev, 171 /*BLENDOP*/, 5 /*MAX*/), DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
            if (least && ok) ok = SUCCEEDED(DofQuadZ(dev, w, h, FOG_Z_SKY, least, -1e9f, 1e9f));
            DofRs(dev, 171 /*BLENDOP*/, 1 /*ADD*/);
        }
        if (g_fogEnd.k > 0.999f && g_fogEnd.w0 < g_fogEnd.w1 && ok) {  // v3.93.1 MIST: what lies past the end is the sky from here on: Low Mist is shared out
            unsigned char b8;                                        // otherwise over the sky (FogVoidShare), and the water's end showed by up to 11 levels
            const float z = DofDepthAt(FogEndLayer(FOG_END_N - 1, &b8), p22, p32);
            if (z > 0.0f && z < 1.0f) ok = DofHfMarkQuad(dev, w, h, z, 8 /*ALWAYS*/, DOF_HF_M1, 3 /*REPLACE*/, 1 /*KEEP*/);
            FogDrawStates(dev);
        }
        DofRs(dev, 52 /*STENCILENABLE*/, 0);
    }
    if (end && holes && gr && gr->fld && gr->fldV && gr->fl.far_ > 0.0f && (lk->type == FTY_LOW || !lk->type)) parts = 2;  // v3.91.2 JOIN: Low Mist, Ground Fog: the things of the room, then the sky or the void with its own map
    // v3.95.1 MIST: Low Mist in any closed room: a slice stands nowhere near its plan's depth there, so "no slice beyond the far wall" (FogSliceTest) left the gaps
    // beside a wall black in the middle of the mist. They get what a wall in that place would get. (Under the open sky all as before)
    if (g_fogEnd.hole && holes && gr && gr->fld && gr->fl.far_ > 0.0f && lk->type == FTY_LOW)
        parts = 2, s_grV = *gr, s_grV.voidW = end ? FOG_HOLE_ALL : holeW, gr = &s_grV;
again:
    if (part && s_sh.mist && (gr->voidW > 0.0f || gr->fldV == gr->fld)) FogSheetVoid(&s_sh, pl->n, gr->voidW > 0.0f);
    else if (part) s_grV = *gr, s_grV.fld = gr->fldV, s_grV.sky = 1, gr = &s_grV;
    if (gr && (!part || gr->sky)) FogSheetMake(crv, gr, pl, -gr->vx / gr->vw, -gr->vy / gr->vh, (w - gr->vx) / gr->vw, (h - gr->vy) / gr->vh, lit != NULL, &s_sh);
    if (two) {  // v3.89 FB: the lamps' light on the nearest and on the farthest colour, once; each slice lies between
        FogLitBuild(lit, lk->farRgb, lit->scat, lit->spec), FogSheetLit(lit, gr, &s_sh, w, h, s_shFar);
        FogLitBuild(lit, lk->nearRgb, lit->scat, lit->spec), FogSheetLit(lit, gr, &s_sh, w, h, s_shRgb);
    }
    cur = -1;  // each slice's stencil test (FogSliceTest: the holes only; read only: write mask 0, every op KEEP), set when it changes
    for (pass = 0; pass < 2 && ok; ++pass) {  // v3.81 F1: 0 the fog, 1 Infrared Vision's lamp (black)
        const FogPlanT *p = pass ? lamp : pl;
        int strips = 0;  // v3.81 F2: Complex Fog's noise strips (the lamp and v3.89's closing slice stay flat): the stages are on
        if (!p || (pass && part + 1 < parts)) continue;
        for (j = 0; j < p->n && ok; ++j) {
            const DWORD col = pass ? FOG_IR_RGB : FogLookRgb(lk, i = g_fogDbg ? j : p->n - 1 - j, p->n);
            const int noisy = !pass && cf && i >= p->nz0 && i < p->nz1;  // v3.89 FB: (Complex Fog: every slice but the closing one)
            float z;
            unsigned qrgb;
            unsigned char qb8;
            if (pass) i = j;
            FogDbgSlice(g_fogDbg, i, col, noisy ? p->n8[i] : p->b8[i], &qrgb, &qb8);  // v3.84 DBG: FogDebug=1: the slice's own hue, a fixed alpha (off: unchanged)
            if (!pass) qrgb = FogDim(qrgb);  // v3.91 GLOW
            if (ty && s_sh.mist ? !s_sh.amax[i] : !qb8) continue;  // v3.90 FOG: + Low Mist
            if (!pass) z = FogSliceZ(1.0f / p->w[i], p22, p32);  // v3.89 FA
            else if (!FogQuadZ(p->w[i], p22, p32, &z)) continue;  // (beyond the far plane or before the near one: none)
            if (noisy != strips) ty ? FogTyStates(dev, noisy) : FogCplxStates(dev, noisy), strips = noisy;
            if (!pass && lit && !two && lit->base != col) FogLitBuild(lit, col, lit->scat, lit->spec), litNew = 1;
            {
                const int t = parts > 1 && !pass ? (part ? FOGT_VOID : FOGT_HOLES) : FogSliceTest(p->w[i], 0, 0.0f, pw, holes, holeW);  // v3.84.1 CORE: mask 0 (FOGT_NONE / FOGT_HOLES)
                if (t != cur) FogSliceStencil(dev, t), cur = t;
            }
            if (!pass && ty) {  // v3.89 FB
                const float gain = noisy ? cf->gain : 1.0f;
                if (two) FogSheetMix(&s_sh, s_shRgb, s_shFar, p->n > 1 ? (float)i / (float)(p->n - 1) : 0.0f, gain, s_shMix);
                ok = SUCCEEDED(FogSheetDraw(dev, h, gr, &s_sh, i, p->n, p22, p32, qb8, gain == 1.0f ? qrgb : FogTyScale(qrgb, gain), two ? s_shMix : NULL, noisy ? cf : NULL));
                if (lit) ++*litQuads;
            } else if (!pass && gr && !g_fogDbg && s_sh.r0[i] < s_sh.nr - 1) {  // v3.89 FA: Ground Fog, the wavering front
                if (lit && litNew) FogSheetLit(lit, gr, &s_sh, w, h, s_shRgb), litNew = 0;
                ok = SUCCEEDED(FogSheetDraw(dev, h, gr, &s_sh, i, p->n, p22, p32, qb8, qrgb, lit ? s_shRgb : NULL, noisy ? cf : NULL));
                if (lit) ++*litQuads;
            } else if (noisy && lit && !g_fogDbg)  // v3.84 FIX1 (F4): Complex + Scatter: the strip on the lit grid
                ok = SUCCEEDED(FogCplxLitGrid(dev, w, h, z, qb8, lit, cf, i, p->n)), ++*litQuads;
            else if (noisy)  // v3.81 F2 Complex (flat colour)
                ok = SUCCEEDED(FogCplxStrip(dev, w, h, z, qb8, g_fogDbg ? qrgb : FogSrcRgb(qrgb, i, qb8), cf, i, p->n));
            else if (!pass && lit && !g_fogDbg)  // v3.84 GRID: lit grid
                ok = SUCCEEDED(FogLitGrid(dev, w, h, z, qb8, lit, i)), ++*litQuads;
            else
                ok = SUCCEEDED(DofQuadZ(dev, w, h, z, (DWORD)qb8 << 24 | (pass || g_fogDbg ? qrgb : FogSrcRgb(qrgb, i, qb8)), -1e9f, 1e9f));
            ++*quads;
        }
        if (strips) ty ? FogTyStates(dev, 0) : FogCplxStates(dev, 0);
    }
    if (ok && ++part < parts) goto again;  // v3.91.2 JOIN
    if (ok && wsp) FogWispDraw(dev, w, h, pw);  // the wisps after the slices (own fault path; v3.84.1: x 1 - the curve at their depth)
    if (holes || st8) DofStDisarm(dev);  // v3.81 F1: our bits back to zero (a failed cleanup is logged there; DofCtxRestore tries again)
    DofCtxRestore(dev);
    return ok;
}
// v3.91.2 EDGE: this frame's end of the world (fog_sim.h kFogSky). The colour is the one the game clears the picture to (0x13C5CBC, set with
// the room's fog and by cut-scenes; `Clear` in the present): it IS the sky, black in the Building World, 200 grey outside the Water Prison
// voidOk: the entry's probe has answered, the room is no open air and its walls have their depth (else a wall without depth would pass for
// the void and take all of the fog): the rooms in a void (w0 = w1) wait for it and are b0's until then
static int McFlag(int n);  // menucheat.inc: a story flag
static void FogEndFrame(DWORD room, float k, int voidOk)
{
    static DWORD s_room;
    static float s_air;  // v3.93.1 MIST
    const FogSkyT *const s = k > 0.0f ? FogSkyOf(room >> 16, room & 0xFFFF) : NULL;
    memset(&g_fogEnd, 0, sizeof g_fogEnd), g_fogEnd.hole = voidOk && !(s && s->w0 < s->w1);
    if (!s || (!(s->w0 < s->w1) && !voidOk)) return;
    __try {
        g_fogEnd.rgb = *(volatile DWORD *)0x13C5CBC & 0xFFFFFFu;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    g_fogEnd.w0 = s->w0, g_fogEnd.w1 = s->w1, g_fogEnd.k = k, g_fogEnd.dark = g_fogDrkK;
    g_fogEnd.sunk = DrkSkyDone();  // v3.91.3 SKY
    // v3.93.1 MIST: only while the walls have their depth (else they would count as sky), and before a black sky only once the motes are there (the Building
    // World's second visit, flag 0x46A). It comes within a third of a second after the room's first probe
    if (room != s_room) s_room = room, s_air = 0.0f;
    if (s->w0 < s->w1 && g_dofHfWhy == DOFHF_FILL && g_dofHfParts > 0 && (g_fogEnd.rgb || (room >> 16 == 5 && McFlag(0x46A))))
        s_air = s_air < 0.95f ? s_air + 0.05f : 1.0f, g_fogEnd.air = s_air;
}
static void FogFrame(void *dev)
{
    const int lv = FogRowGet(0);
    const int ty = FogTyOn(lv);  // v3.89 FB: one of the seven kinds of fog (else Off or Custom, the old rows' fog)
    int phase, play, capture, roomDrawn, r302, fp302, gate, gpu, spec, quads = 0, gateLv, cplx, gphase;
    DWORD room;
    float dt, pw = 0.0f, fig[2][2], specK = 1.0f;
    int figOk = 0, playerOk = 0, sketch = 0;
    Viewport8 vp;
    LARGE_INTEGER t0, t1;
    g_pe.now.hook = 1, g_pe.now.k0 = g_fogK;  // v3.88 G: post.inc's pause check line
    g_fogDrkK = 1.0f;  // v3.91 GLOW (a fault inside FogDraw may have left it)
    FogDrkHooks();
    FogCrvOff();  // v3.84.1 CORE: FogFrameAlphaAt = 0 unless this frame's slices are drawn (before any early return)
    spec = FogSpecNow();
    cplx = !ty && FxrFogStyle() == FXR_STYLE_COMPLEX && !g_fogCplxOff;  // v3.81 F2: Fog Style
    gateLv = FogGateLevel(lv != FTY_OFF ? FOG_LOW : FOG_OFF, spec);  // v3.81 F1: Infrared Vision's lamp draws with the Fog row Off too
    if (g_fxOn && g_fx[FX_FILTER] == FXF_SKETCH && gateLv != FOG_OFF && !FxCutOff()) {  // v3.83 FL (E2): no Refined fog under Memo Sketch (Simple
        static int s_skLogged;  // or Complex), as if the Fog row were Off: far edges exist for its edge passes to find (the fog
        if (!s_skLogged++)      // flattened everything past its start to one tone: no line); the Fog rows keep their values
            Log("fog: Memo Sketch draws: no fog under it (its edge passes need the far walls' steps; the Fog rows keep their values)");
        gateLv = FOG_OFF, sketch = 1;
    }
    g_fogWantsFill = 0;
    fp302 = FogR302Now(DofIsRoom302(*(volatile int *)0xFD5A90), *(volatile int *)0xFD5C20);  // v3.102.0 SC302 (with fog Off too: a pause may switch it on)
    if (g_fxFrame - g_fogGmFrame > FOG_GAP_N) FogGateNone(&g_fogGm, FOGG_NOTPLAY);  // v3.88 G: a load or a movie lay between
    g_fogGmFrame = g_fxFrame;
    if (gateLv == FOG_OFF || g_fogFailed) {  // Off: nothing read, nothing drawn (depth of field exactly as v3.79)
        g_fogK = 0.0f, g_fogLastT = 0, g_fogCutT = 0.0f, g_fogAnc = 0.0f;
        FogGateNone(&g_fogGm, sketch ? FOGG_SPIRIT : FOGG_OFF);  // v3.88 G (Memo Sketch switched off: the fog at once, as Spirit Vision)
        return;
    }
    phase = *(volatile int *)0xFD5C20, capture = *(volatile int *)0x12E3E2C == 1, play = FxGameplay();
    room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    roomDrawn = *(volatile int *)0xFD6C78 != 0, r302 = DofIsRoom302(room >> 16);
    if (!g_dofQf.QuadPart) QueryPerformanceFrequency(&g_dofQf);
    QueryPerformanceCounter(&t0);
    dt = g_fogLastT && g_dofQf.QuadPart ? (float)((double)(t0.QuadPart - g_fogLastT) / (double)g_dofQf.QuadPart) : 0.0f;
    g_fogLastT = t0.QuadPart;
    if (play) {
        DofRoomTick(room);  // (idempotent: DofFrame's own call then finds the room already set)
        if (room != g_fogRoom) g_fogRoom = room, g_fogElig = 0, g_fogGateWas = -1, g_fogRoomOff = 0, g_fogGuardWas = -1, g_fogAnc = 0.0f,
            g_fogGm.fresh = 1, g_fogRoomSaid = 0, g_fogRoomMem = FogRoomFind(&g_fogRooms, room);  // v3.88 G
        if (g_dofProbeState && !g_fogRoomSaid) g_fogRoomSaid = 1, g_fogRoomMem = FogRoomSay(&g_fogRooms, room, g_dofProbeState);
    }
    gpu = BgGpuLevel();
    gphase = FogCutPhase(g_fogCutscenes, phase);  // v3.84 CPLX: In Cutscenes On: a cut-scene (phase 1) is drawn as play
    gate = FogGateSpirit(FogGate(gateLv, play, gphase, roomDrawn, fp302, g_dofProbeState, gpu >= BGG_OFF, g_fogFailed),
                         spec == FOGX_SPIRIT && !cplx && !ty);  // v3.81 F2: Complex's layers draw under Spirit Vision (BUILD_PLAN 3)
    if (gate == FOGG_SPIRIT && !g_fogSpiritSeen) {  // v3.80 E4b: once a session (as depth of field's DF359 line)
        g_fogSpiritSeen = 1;
        Log("fog: Spirit Vision draws: the fog keeps out of it (its edge pass would turn the fog's depth steps into lines; depth of "
            "field keeps out too; the Fog row says \"Not with Spirit Vision.\")");
    }
    gate = FogGateGuess(&g_fogGm, gate, gpu < BGG_OFF && FogRoomGuess(&g_fogRooms, g_fogRoomMem), g_fogK);  // v3.88 G: PROBEWAIT -> ENTER, ROOMOFF -> UNGUESS
    if (gate == FOGG_PROBEWAIT || FogGateDraws(gate)) {
        if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &vp)) || !FxOnBackBuffer(dev)) return;
        playerOk = DofPlayer(&vp, &pw, fig, &figOk);
    }
    if (gate == FOGG_PROBEWAIT || gate == FOGG_ENTER) {  // depth of field's probe only runs while its gate is on: with In Play Off the fog runs it
        const int dofGate = DofGateSpirit(DofGateRows(DofPlayGet(), DofCutGet(), play, phase, roomDrawn, r302),
                                          DofSpiritNow(), g_dofSpiritKeep);
        ++g_fogElig;
        if ((dofGate != DOFG_ON || g_dofFailed) && playerOk && pw > DOF_F_NOFOCUS && !capture && !GtFadeLiveNow() &&
            g_fogElig >= (unsigned)DOF_PROBE_AFTER * (unsigned)(1 + g_dofProbeTries)) {
            float figc[2][2];
            memcpy(figc, fig, sizeof figc);
            DofProbeStep(dev, room, pw, figc, figOk, &vp, "fog");
            gate = FogGateSpirit(FogGate(gateLv, play, gphase, roomDrawn, fp302, g_dofProbeState, gpu >= BGG_OFF, g_fogFailed), 0);
            gate = FogGateGuess(&g_fogGm, gate, gpu < BGG_OFF && FogRoomGuess(&g_fogRooms, g_fogRoomMem), g_fogK);  // v3.88 G
        }
    }
    g_fogWantsFill = FogGateWants(gate);  // v3.88 G (was FogGateDraws): 1 in the pause too  // v3.81 F1: DofFrame asks the next room draw for the walls' capture (one frame late)
    if (gate != g_fogGateWas && !(gate == FOGG_ROOMOFF && g_fogGateWas == FOGG_UNGUESS)) {  // v3.88 G: UNGUESS said it  // each change of reason once per room (verbose; the room-off one always)
        static volatile LONG s_q, s_q2;
        if (gate == FOGG_ROOMOFF || gate == FOGG_UNGUESS) {
            g_fogRoomOff = 1;
            if (LogQuota(&s_q2, 30))
                Log("fog: stage %lX room %lX: off in this room: the depth probe found %s (flat or player-only depth; the Fog row "
                    "says \"Not available in this room.\")", room >> 16, room & 0xFFFF, kDofProbeName[g_dofProbeVerdict]);
        } else if (LogQuota(&s_q, 300)) {
            LogV("fog: stage %lX room %lX: %s", room >> 16, room & 0xFFFF, kFogWhy[gate]);
        }
        g_fogGateWas = gate;
    }
    // v3.88 G: the strength and the close-up rule's blend (held in the pause, in full in the first frame after it: the contract there)
    FogGateStep(&g_fogGm, gate, g_fogCutscenes, phase, dt, &g_fogK, &g_fogCutT);
    g_pe.now.gate = gate;
    if (gate == FOGG_PAUSE && FogLitFresh(g_fogGridHave, (unsigned)g_fogGridStamp, (unsigned)g_fxFrame))
        g_fogGridStamp = g_fxFrame;  // v3.88 G: the lamps stand too: Scatter's light is there in the first live frame (was one flat frame)
    if (!(g_fogK > 0.0f) || g_fogGm.snap) g_fogAnc = 0.0f;  // (v3.88 G: + the camera cut)  // fix round 1 R1: the fog faded out: the anchor starts again on its target
    if (!FogFrameDraws(g_fogK, roomDrawn, g_dofProbeState, gpu >= BGG_OFF, gate)) return;  // (fix round 1 R4: fog_sim.h, tested)
    g_bgGpuDofStamp = g_bgFrameNo;  // (the GPU ladder's depth levels are useful while the fog draws)
    {
        static FogPlanT s_pl;  // (game thread only)
        static FogCurveT s_crv;  // v3.84.1 CORE: this frame's curve (fog_sim.h FogCurveMake)
        static FogLookT s_look;  // v3.89 FA: what the fog is made of this frame (fog_sim.h; NOTES_FA.md: the contract)
        float holeW, wallW = 0.0f;
        int who;
        static FogLitT s_lit;  // v3.84 GRID: Scatter's lamp-lit vertex colours
        static FogCplxFrameT s_cf;  // v3.81 F2
        static FogGroundT s_gr;     // v3.84 CPLX
        const FogCplxFrameT *cf = NULL;
        FogLitT *lit = NULL;
        const FogGroundT *gr = NULL;
        int wsp;  // v3.84 MERGE: the wisps prepared this frame (drawn inside FogDraw)
        const FogPlanT *lamp = NULL;
        static FogTyTexT s_tyTex;   // v3.89 FB: a type's noise, fixed in the world
        unsigned rgb;
        int litQuads = 0, scat, litWhy = 0, guard, closed, noisy = 0, layer = 0;
        const int nSl = FogSlicesN(FOG_LOW, 0, gpu >= BGG_HALF);  // (v3.83's count: Infrared Vision's lamp plan)
        if (ty) g_fogTyBreath = FogTyBreath(g_fogTyBreath, dt);  // v3.89 FB (only drawn frames come here: it stands in the pause)
        FogLookNow(room >> 16, spec, g_fogTyBreath, g_fogTyLayer, &s_look);
        if (s_look.ground && !g_fogDbg && FogGroundPhaseOk(phase))  // v3.84 CPLX  (v3.89 FB: before the curve: Low Mist asks whether it has a floor)
            layer = FogGroundFrame(&s_gr, &s_look, playerOk ? pw : 0.0f, playerOk, fig, figOk, &vp);
        if (ty && s_look.type == FTY_LOW) {
            const float to = layer ? 1.0f : 0.0f, m = dt / FOG_EASE_S;
            if (g_fogTyLayerWas < 0.0f || g_fogAnc == 0.0f) g_fogTyLayer = to;  // (the first frame, a camera cut: at once)
            else g_fogTyLayer = to > g_fogTyLayer ? (g_fogTyLayer + m < to ? g_fogTyLayer + m : to) : g_fogTyLayer - m > to ? g_fogTyLayer - m : to;
            g_fogTyLayerWas = to;
            FogLookNow(room >> 16, spec, g_fogTyBreath, g_fogTyLayer, &s_look);
        }
        rgb = s_look.nearRgb;
        g_fogDrkK = DrkPicture() ? DrkFog() : 1.0f;  // v3.91 GLOW: the ground outside, then this frame's fog
        specK = FogVisionK(spec, s_look.weight.level);  // v3.89 FB: by Density too (was FogColour's, FogCplxSpecK's one number)
        g_fogLampP = s_look.lampP > 0.0f ? s_look.lampP : 2.0f;
        scat = s_look.scatter;
        // v3.89 FA: one curve (fog_sim.h FogCurveMakeW) from HER depth; nobody to count from (hidden, missing, a cut-scene without
        // her): the stand-in depth, reached at 60 units a second from her last place; a camera at her eyes: from the camera
        who = FogWhoNow(playerOk, pw);
        g_fogAnc = FogWhereStep(g_fogAnc, who, pw, dt);
        if (lv != FOG_OFF) FogCurveMakeW(&s_look.weight, g_fogAnc, who != FOGP_NONE, FogSinPitchNow(), g_fogK * specK * FogCutK(g_fogCutT), &s_crv);
        else s_crv.on = 0;  // (Fog Off under Infrared Vision: its lamp alone)
        if (ty && s_look.noise && s_crv.on && !g_fogDbg) DofDevCheck(dev), noisy = FogTyNoiseTex(dev, s_look.type, s_look.weight.level, spec);  // v3.89 FB (before any state is saved)
        if (noisy) FogCurvePlanN(&s_crv, gpu >= BGG_HALF, g_fogTyLut.mean, FTY_FLAT_Y, FTY_NOISE_W, &s_pl);
        else FogCurvePlan(&s_crv, gpu >= BGG_HALF, &s_pl);
        if (g_fogCutT > 0.0f && s_pl.n > 0) {  // v3.84 CPLX: In Cutscenes: no nearer than 600, nor than the scene's focus x 1.5
            // v3.84.1 CORE: the curve and its slices move out (a translation: FogCurveCutShift), the exported curve with them
            const int sceneOn = *(volatile int *)0x137FA1C != 0 && *(volatile int *)0x137FA10 != 0;  // (dof.inc DofFrame's reads)
            const float sceneF = *(volatile float *)0x137FA04;
            FogCurveCutShift(&s_crv, &s_pl, FogCutMinStart(sceneOn, sceneF), g_fogCutT);
            if (phase == 1 && !g_fogCutN++)
                Log("fog: In Cutscenes: first cut-scene frame drawn: the fog from view depth %.0f (at least %.0f; the scene's focus %s %.0f), "
                    "top x %.2f (Fog %s)", s_crv.wOff, FogCutMinStart(sceneOn, sceneF), sceneOn ? "at" : "off, was", sceneF,
                    FogCutK(g_fogCutT), kFtyName[lv]);
        }
        if (spec == FOGX_IR && FogIrLampPlan(playerOk ? pw : 0.0f, g_fogK, nSl, &g_fogIrLamp)) lamp = &g_fogIrLamp, g_fogIrLampFrame = g_fxFrame;
        if (s_pl.n <= 0 && !lamp) { g_fogDrkK = 1.0f; return; }  // v3.91 GLOW
        FogGridInstall();  // v3.84 GRID: the first frame the fog draws (once; its own byte checks; refused: the fog draws as before)
        // v3.81 F1 (NOTES_B 1, the One Truth room's hard line): the walls' depth fill BEFORE the slices (it ran only inside DofFrame,
        // after the fog, and not at all with depth of field Off). Strictly sequential: DofHfRun saves and puts back g_dofCtx itself,
        // then FogDraw saves its own. DofFrame skips its call this frame (g_dofHfDoneFrame)
        if (g_dofHfDoneFrame != g_fxFrame && gate != FOGG_UNGUESS) DofHfRun(dev, room, 0, 0, 1);  // v3.86 PV2: (pvlive.inc PvvBegin ran it already in a pause's frame)
        g_dofHfDoneFrame = g_fxFrame;
        closed = g_dofHoleProbed ? DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles) == DOFH_WALL : DofHfKnownClosed((unsigned long)room);
        if (!g_dofHoleProbed && g_fogRoomMem && g_fogRoomMem->st == 1) closed = closed || g_fogRoomMem->closed;  // v3.88 G: as the last visit found it
        guard = DofFogHoleGuard(closed, g_dofHfWhy, g_dofHfParts);
        // v3.84 MASK (INV_FX C, the user: looking up = "Same as level view"): the no-depth pixels fog like the room's far wall (the
        // probe's farthest real band, dof_sim.h DofHoleWallW), closed room or open air; no estimate: v3.81 / v3.83 as before
        if (g_dofHoleProbed) wallW = DofHoleWallW(g_dofHoleHist, g_dofHoleF, playerOk ? pw : 0.0f);
        if (g_fogRoomMem && g_fogRoomMem->st == 1) {  // v3.88 G: this room's far wall for its first frames (FOGG_ENTER) next time
            if (g_dofHoleProbed) g_fogRoomMem->closed = closed, g_fogRoomMem->wallW = wallW;
            else wallW = g_fogRoomMem->wallW;
        }
        holeW = FogHoleW(wallW, guard, s_crv.on ? s_crv.pw : 0.0f);  // v3.89 FA: + her depth
        guard = guard || holeW < FOG_HOLE_ALL;  // (the line below: logged when the holes' rule changes)
        FogEndFrame(room, s_pl.n > 0 ? g_fogK : 0.0f, g_dofHoleProbed &&
                    DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles) != DOFH_SKY && (!closed || g_dofHfWhy == DOFHF_FILL || g_dofHfWhy == DOFHF_STALE));
        if (g_fogEnd.w1 > 0.0f) holeW = FOG_HOLE_ALL, guard = 2;  // v3.91.2 EDGE: an open sky or a void (2: its own words in the line below)
        if (gate == FOGG_UNGUESS) holeW = g_fogHoleWas, guard = g_fogGuardWas;  // v3.88 G: no step while a wrong guess thins out
        g_fogHoleWas = holeW;
        if (guard != g_fogGuardWas) {
            static volatile LONG s_q;
            if (LogQuota(&s_q, 60))
                LogV("fog: stage %lX room %lX: %s%.0f; the walls' depth fill is %s", room >> 16, room & 0xFFFF, guard == 2 ?
                     "an open sky or a void: it takes all of the fog; things far off (none in a void) go over to its colour up to view depth " : !guard ?
                     "no hole mark (no depth estimate; the no-depth pixels take every slice, as v3.83)" : wallW > 0.0f ?
                     "the no-depth pixels (open ceiling, sky) fog like the room's far wall at view depth " : "a closed room with no depth "
                     "estimate: its no-depth walls fog like a wall at view depth ", guard == 2 ? g_fogEnd.w1 : guard && holeW > 0.0f ? holeW : 0.0f,
                     (unsigned)g_dofHfWhy < DOFHF_N ? kDofHfWhy[g_dofHfWhy] : "?");
            g_fogGuardWas = guard;
        }
        if (g_fogDbg) {  // v3.84 DBG: FogDebug=1: the picture is the slices' hues only (flat, no noise, no Scatter glow); ONE line a room
            static DWORD s_dbgRoom = 0xFFFFFFFFu;
            if (room != s_dbgRoom) {
                static volatile LONG s_q;
                s_dbgRoom = room;
                if (LogQuota(&s_q, 200))
                    Log("fog debug: stage %lX room %lX: her view depth %.0f (anchor %.0f), planned start w %.0f, last w %.0f, %d slice(s), "
                        "veil %.3f, top %.3f, L %.0f, span -%.0f .. +%.0f, depth probe %d (%s), "
                        "hole guard %s (holes fog to w %.0f), Fog %s, Density %s, %s (%s), light grid hook %s (the grid is not dimmed in the debug view), "
                        "Scatter %s (no lamp term in the debug view), Ground Fog %s (no ground factor in the debug view), In Cutscenes %s "
                        "(cut-scene blend %.2f), Wisps %s (none in the debug view)",
                        room >> 16, room & 0xFFFF, playerOk ? pw : 0.0f, g_fogAnc,
                        s_pl.n > 0 ? s_pl.w[0] : 0.0f, s_pl.n > 0 ? s_pl.w[s_pl.n - 1] : 0.0f, s_pl.n,
                        s_crv.veil, s_crv.top, s_crv.L, s_crv.F, s_crv.B, g_dofProbeState,
                        kDofProbeName[g_dofProbeVerdict], guard ? "on" : "off", holeW >= FOG_HOLE_ALL ? -1.0f : holeW,
                        kFtyName[lv], kFogWName[s_look.weight.level],
                        ty ? "its own look" : cplx ? "Complex" : "Simple", kFogSpecName[spec], g_fogGridOn == 1 && !g_fogGridFault ? "on" : "off",
                        kFogScatName[scat], kFogGrName[s_look.ground],
                        g_fogCutscenes ? "On" : "Off", g_fogCutT, kWspName[(unsigned)s_look.wisps < WSP_N ? s_look.wisps : 0]);
            }
        }
        if (cplx && s_pl.n > 0) DofDevCheck(dev);  // v3.81 F2: a new device forgets the old one's noise first (idempotent)
        if (cplx && s_pl.n > 0 && !g_fogDbg && FogNoiseTex(dev)) {  // v3.81 F2 (no noise texture on this device: Simple, logged once there)
            FogCplxFrame(&s_cf, s_pl.n, spec, dt, s_look.wind);
            s_cf.ty = NULL;
            if (!g_fogCplxOff) cf = &s_cf;
        }
        // v3.84 GRID (the user: "Scattering should scatter the fog not the lights"): Scatter Low / High = the fog lit by the lamps
        // near it (foglit_sim.h), from the light grid's cells of the last frame; anything missing: flat fog (no glow, never an error)
        if (scat != FOGS_OFF) {
            litWhy = FogLitWhy(g_fogDbg, ty ? s_look.litK : FogLitK(scat, spec, 0), g_fogGridOn == 1 && !g_fogGridFault,  // v3.84 FIX1 F4: Complex lit too
                               FogLitFresh(g_fogGridHave, (unsigned)g_fogGridStamp, (unsigned)g_fxFrame), s_pl.n);
            s_lit.k = ty ? s_look.litK : 0.0f, s_lit.cap = ty ? s_look.litCap : 0.0f;  // v3.89 FB
            if (!litWhy) FogLitBuild(&s_lit, rgb, scat, spec), lit = &s_lit;
            if (litWhy != g_fogLitWhyWas) {
                static const char *const kW[7] = { "drawn (the fog glows round the lamps)", "the debug view (plain hues)",
                    "this filter has no lamp term (Thermal / Spirit Vision)", "the light grid is not hooked", "no lamps lit last frame (or "
                    "the grid did not run)", "(not used since v3.84 FIX1)", "no fog slices (the Fog row Off)" };
                static volatile LONG s_q;
                if (LogQuota(&s_q, 60)) LogV("fog: Scatter %s: %s", kFogScatName[scat], kW[litWhy]);
                g_fogLitWhyWas = litWhy;
            }
        }
        if (s_pl.n > 0 && layer) gr = &s_gr;  // v3.84 CPLX
        if (s_pl.n > 0 && !g_fogDbg) gr = FogWaveFrame(gr ? &s_gr : NULL, &s_gr, &s_look, &s_crv, playerOk, playerOk ? pw : 0.0f, spec, dt, &vp);  // v3.89 FA2
        if (noisy && gr && gr->wv.on) {  // v3.89 FB: the banks: where the camera stands in them
            FogTyWind(g_fogTyWind, s_look.type, spec, dt);
            FogTyTexMake(&gr->wv, s_look.type, (const float (*)[2])g_fogTyWind, &s_tyTex);
            s_cf.ty = &s_tyTex, s_cf.gain = g_fogTyLut.gain, cf = &s_cf;
        } else if (!cplx) s_cf.ty = NULL;
        if (ty) FogFleckStep(&g_fogFleckMv, s_look.type, dt);
        wsp = FogWispPrep(dev, lv != FTY_OFF ? s_look.weight.level + 1 : 0, &s_look, spec, g_fogK, playerOk ? pw : 0.0f, figOk ? fig : NULL, &vp, gr, dt, phase);  // v3.84 WISP (FIX1 F1: none in a cut-scene)
        if (ty && s_look.flecks && phase != 1 && !g_fogDbg && gpu < BGG_HALF && gr && gr->wv.on) wsp |= FogFleckPrep(dev, &s_look, gr, &g_fogFleckMv, g_fogK, spec);  // v3.89 FB: the GPU ladder drops them first
        // v3.84.1 CORE: the wisps (inside FogDraw) and the later sprites read it. Fix round 2 (Codex p2 P2-1): published BEFORE
        // FogDraw (the wisps need it) with this frame's stamp, cleared on every failure: a failed draw here, nothing drawn, or a
        // fault inside FogDraw (DofFrameC's handler -> FogFail -> FogCrvOff). The light grid (0x433F2E) never reads it: its dim is
        // armed below only after FogDraw drew (FogArmSet, cleared at the hook's entry by FogGridVisit)
        if (s_pl.n > 0) FogCrvPublish(&s_crv);
        if (!FogDraw(dev, &s_pl, &s_crv, &s_look, lit, lamp, holeW, playerOk ? pw : 0.0f, cf, gr, wsp, &quads, &litQuads)) {
            g_fogDrkK = 1.0f;
            FogFail("a fog quad could not be drawn");  // (FogFail clears the curve: FogCrvOff)
            return;
        }
        g_fogDrkK = 1.0f;  // v3.91 GLOW
        if (quads <= 0) FogCrvOff();  // (nothing drawn: e.g. a failed hole mark, or every slice beyond the far plane)
        FogWispLog(room, playerOk ? pw : 0.0f, spec);  // v3.84 WISP: the once-a-room line (drawn inside FogDraw)
        {   // v3.84 GRID: the light grid (after us in this frame) dimmed by the fog that was drawn; v3.84.1 CORE (Revision 1 F6): by
            // DEPTH, the near sum x (1 - a(pw)), the far sum x (1 - a(pw + B + 2 L)) (foglit_sim.h FogGridFactors; eased, x the
            // filter's k; Infrared Vision's lamp counted at the same depths), whatever Scatter says
            // v3.86 LT: these two factors are the fallback (near: a(max(pw, 1500))); the arm lets the lamp hook dim each lamp
            const float wN = FogSumNearW(s_crv.pw) + s_crv.wOff, wF = FogSumFarW(&s_crv) + s_crv.wOff;
            FogGridFactors(s_pl.n > 0 ? &s_crv : NULL, lamp ? FogAlphaAt(lamp, wN) : 0.0f, lamp ? FogAlphaAt(lamp, s_crv.on ? wF : 1e30f) : 0.0f,
                           &g_fogGridDimN, &g_fogGridDimF);
            if (g_fogGridOn == 1 && quads > 0 && !g_fogDbg) FogArmSet(&g_fogGridArm, (long)g_fxFrame);  // v3.84 FIX1 F5: never in FogDebug
        }
        QueryPerformanceCounter(&t1);
        ++g_fogDrawnN, g_pe.now.fog = quads > 0;  // v3.88 G
        if (!g_fogFirst++) {
            const FogPlanT *lg = s_pl.n > 0 ? &s_pl : &g_fogIrLamp;  // v3.81 F1: Fog Off under Infrared Vision: the lamp's depths
            Log("fog: first frame drawn (weight %s, at most %.0f %%; Fog %s, Density %s, Colour %s%s, %s%s): %d quad(s) from view depth %.0f to %.0f (her depth %.0f), "
                "%.2f ms", kFogWName[s_look.weight.level], 100.0f * s_look.weight.ceil, kFtyName[lv], kFogWName[s_look.weight.level], kFttName[FogRowGet(2)],
                FogRowGet(2) == FTT_WORLD ? " (this world's tint)" : "", kFogSpecName[spec], lamp ? ", its lamp's black falloff" : "",
                quads, lg->n > 0 ? lg->w[0] : 0.0f, lg->n > 0 ? lg->w[lg->n - 1] : 0.0f, pw,
                g_dofQf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)g_dofQf.QuadPart : 0.0);
        }
        if (cf && !cf->ty && !g_fogCplxN++)
            Log("fog: Complex Fog: first frame drawn: %d noise strip(s) of %d rows (the same draw calls as Simple), from view depth %.0f "
                "to %.0f, %s (%s)", s_pl.n, FOG_CPLX_ROWS, s_pl.w[0], s_pl.w[s_pl.n - 1], s_cf.gs ? "thick below the horizon" :
                "flat bands (no horizon)", kFogSpecName[spec]);
        if (ty) {  // v3.89 FB: once a session for each kind
            static unsigned s_said;
            if (!(s_said >> lv & 1u)) {
                s_said |= 1u << lv;
                Log("fog: %s, Density %s: first frame drawn: %d layer(s), %s, colours %06X .. %06X, %d wisp(s), %d fleck(s)", kFtyName[lv], kFogWName[s_look.weight.level],
                    quads, cf ? "banks fixed in the world" : s_look.noise ? "even (no banks: no noise texture or no usable camera)" : "even", s_look.nearRgb, s_look.farRgb,
                    g_wspDrawn, g_fogFleckDrawn);
            }
        }
        if (lit && litQuads > 0 && !g_fogLitN++)
            Log("fog: Scatter %s: first lamp-lit frame: %d slice(s) as 17 x 12 grids from the light grid's cells (lamp term k %.2f, %s)",
                kFogScatName[scat], litQuads, ty ? s_look.litK : FogLitK(scat, spec, 0), kFogSpecName[spec]);
    }
}
