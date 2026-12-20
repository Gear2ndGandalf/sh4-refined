// ================================================================ v3.43 DF343: Depth of Field (depth slices) and its page
// Request: USER_FEEDBACK_v342 ("Go ahead and attempt ... depth of field"); the decision (USER_FEEDBACK_v341 / v342):
// Refined native depth slices (depth-tested full-screen quads mark the stencil before the light grid 0x433F00
// overwrites the depth in many rooms); focus = the player's view depth (cut-scenes: the camera's target); Off /
// Cut-scenes / Always + Strength Low / High (v3.45 QS345: Low / Medium / High); its own page with a split-view preview; default Off.
// Plan: staging/v343_feedback/w4_dof/PLAN.md. Pure logic: dof_sim.h (test\dof_sim_test.c). Included by sh4windowmod.c
// after shadows.inc (screenfx.inc's device helpers: FxSave / FxBase / FxRestore, FxVtx4, the ps.1.1 token macros,
// FxDrawPic, FxPrevLoad, FxPanel, FxOnBackBuffer, FxGameplay; nothing of shadows.inc is used).
//
// The sites (byte-checked, all or nothing, listed in SH4WM_Patches):
//   0x4EFBCA `call 55DD80` in the render frame 0x4EFBC0, right after the game's own cut-scene depth of field 0x566AE0
//   and before the light grid (`call 433F00` at 0x4EFBDC; 0x55DD80 is its light count) -> `call hkDofGrid`, which runs
//   DofFrame and tail-jumps to 0x55DD80 (its eax is the caller's). Here the 3D scene, the shadow composite and its
//   stencil clear (0x560080) are done and the depth is the scene's in every room. Not a Playable Eileen hook nor in a
//   cheat-table span (ct_conflicts --span 0x4EFBCA-0x4EFBCE: none).
//   0x402E0D (the device reset's `call 401000`, shadows.inc's hook when it is in): chained, not replaced: the call
//   target found there is kept and jumped to after our render targets are released (D3D8 Reset fails while any exists).
//   (v3.43's chain at 0x526A53 for its own page is gone in v3.44: the Screen Effects page's hook calls DofFxPreview.)
// Per frame (Always, or Cut-scenes in a cut-scene; play / cut-scene phases only, the room's geometry drawn, a focus):
//   1. the back buffer copied (CopyRects) into a full-size texture of ours, then down in 2x steps (4 x 4 box each, a
//      4-tap ps.1.1 shader): half, quarter, eighth; the eighth drawn back up into a quarter-size target (tent);
//   2. the stencil's top four bits cleared, then the slices (dof_sim.h DofMakePlan) drawn as depth-tested full-screen
//      quads, colour off, REPLACE: the code of the farthest far slice the scene lies behind, or of the nearest near
//      slice it lies in front of;
//   3. for each code that blurs: its level drawn full screen with stencil EQUAL (the 4-tap tent from that level);
//   4. the top four stencil bits cleared again (nothing after 0x4EFBCA reads the stencil: its users are the shadow
//      volumes / composite and the haunting dark 0x42E400, all in the 3D pass); every state put back.
// The depth probe: once per room visit, after DOF_PROBE_AFTER eligible frames, a map of the depth against 8 fixed view
// depths is drawn into a target of ours with the game's depth buffer and read back (one GPU sync per room) on a grid
// and along the player's figure: a flat map or a figure missing from the depth turns the effect off in that room (logged).
// Off this session (logged) on any failure: a shader, a render target three times in a row, the copy, a draw, a fault.
//
// v3.44 DF344 (USER_FEEDBACK_v343 4: "Depth of Field shows in preview but not in-game"; the log: drawn in 0 of 16593
// asked frames, "no focus" every frame): the matrix buffer handed to 0x55BF50 (DrawCameraGetScreenProjView) was not
// 16-byte aligned; the game's SSE matrix multiply (Vu0MulMatrixSse, gMathMtxMul) stores with movaps, so every call
// faulted inside our __try and the player's depth was never read: no focus, nothing drawn, the pause copies without a
// depth map (the page always showed preview.dds). g_dofM is aligned now. Every frame the effect is asked for gets a
// reason (dof_sim.h DOFN_*), counted per room in the room line, the first of each kind in a room logged.
// The rows moved onto the Screen Effects page (after Otherworld Lens; sh4windowmod.c's table build calls DofBuildRows),
// its preview shows the depth of field (screenfx.inc FxBackdropFilter calls DofFxPreview); Option 3's Hide Icon is stock
// again and the separate page and its 0x526A53 chain are gone.
// v3.47 DF347 (USER_FEEDBACK_v346 2: "the DoF should be eased into, but currently has a hard starting point"): every
// blur level is reached through four thin slices a quarter level apart (dof_sim.h kDofRamp, centred on v3.46's steps);
// the composite draws each whole level opaque over the codes that reach it (stencil LESSEQUAL) and blends the next level
// over the codes between two levels at 25 / 50 / 75 % (screenfx.inc's kPsPpUp, bloom's proven up-step, SRCALPHA); the
// far side and the near side are marked and composed one after the other (the top stencil bits cleared in between). The
// pause's depth map holds a strength-free depth index (DofMakeBandList); the page marks any strength from it by alpha
// tests. Without the blend shader the steps fall back to whole levels (logged once).
// v3.70.1 DF3701 (the Wall Boss room, stage 0x0B room 7; staging/v3701/research/R3_WALLBOSS_DOF.md): a focus farther than
// DOF_F_DEEP (1500) widens the sharp band on both sides and spreads its steps (dof_sim.h DofGridW; the pause's depth map the
// same); the budget's GPU ladder level 1 draws every other quarter step (DofPlanHalf, still blended; v3.69 whole levels: hard
// band edges). Hidden [ScreenEffects] DofDeepFocus=0: v3.70's band rule.
// v3.52 FX352 (USER_FEEDBACK_v351 D3: "Depth of Field switches off when the camera is very close"; the log: "the player is
// nearer than 150 (a first-person view)" in 10639 frames, 7733 of them in one Subway World room): first person is the
// game's own state only (Room 302's camera: stages 1 / 0x0A, the camera dispatch 0x4FF900; the views of another place:
// the room's geometry off). A player nearer than 150 is a focus (dof_sim.h DOFF_CLOSE): on her, the far side only
// (DofPlanFarOnly), no snap between the close and the ordinary focus; the room line counts the close frames, the first
// close shot of a room is logged; the pause's preview drops the near side when its copy was taken close.
// v3.59 DF359 (USER_FEEDBACK_v358: "Weaken Depth of Field Medium and High a bit. Add an Ultra parameter."; "Depth of Field
// affects Spirit Vision."): Strength Low / Medium / High / Ultra, Medium and High a bit gentler, Ultra = v3.58's High
// (dof_sim.h kDofRamp; the ini words stay, Ultra is new; a v3.45 .. v3.58 Medium / High is kept and the change logged once,
// the marker DofStrengthV raised to 359). In a frame Spirit Vision draws its edge world, nothing is blurred (DofGateSpirit:
// its world is built from the frame at 0x4EFBFD, after this hook; the blurred frame gave faded lines and false contours);
// the Effects preview follows the page's Filter the same way. Hidden [ScreenEffects] DofSpirit=1: v3.58's order.
// Plan: staging/v359_feedback/w2_dof/PLAN.md.
// v3.71 DF371 (staging/v371/BUILD_PLAN_371.md P1; QA 3 of v3.70.1, the Wall Boss room with the Game camera: "the hard
// starting blur line ... clearly above the player"): the depth feather. DofMark draws each slice as D sub-quads spread over
// its step's depth gap, each alpha-tested against a 4 x 4 ordered dither (g_dofDither, MANAGED, made once a device, freed
// with our targets), so a code fades in over depth as a fine dither instead of starting on one pixel row (dof_sim.h
// DofFeatherPlan, centred on the old slice; D = 1: v3.70.1). Hidden [ScreenEffects] DofFeather (default 4); the GPU
// ladder's half-step levels draw 2. The composite and the pause's preview (marked from its depth map) are unchanged.
// And Effects > Depth of Field's rows are In Play and In Cutscenes (Off / Low / Medium / High / Ultra each, [ScreenEffects]
// DofPlay / DofCutscene; Codex Sol I04), migrated once from DepthOfField + DofStrength, which are kept in step for a
// rollback (dof_sim.h DofRowsMigrate / DofRowsLegacy); every frame takes its phase's row (DofGateRows, DofPhaseStr), the
// Effects preview the row under the cursor on that page, else In Play (DofPrevRow).
// v3.74 FR374 (staging/QUEUE.md "a focus radius round the player"; a hidden prototype, default off): [ScreenEffects]
// DofRadius=1 blurs by the distance from HER in the scene when the camera is far (dof_sim.h DofRadWeight / DofRadEase: the focus
// beyond DOF_RAD_F0 .. F1, eased in time; not the Shoulder camera, not in cut-scenes): nested spheres round her body's centre
// mark the stencil codes (DofRadMark: each sphere whole, ZFUNC GREATER, INVERT under a write mask: SH4's depth runs backwards,
// near 1, far towards 0), then both sides' slices raise codes over them and one composite draws all (DofDrawSides' radius
// branch). DofRadiusInner / DofRadiusOuter (0 = the Normal preset). DofRadius=0: every draw and state as v3.73.
#include "dof_sim.h"

typedef HRESULT(STDMETHODCALLTYPE *DofSetRT_t)(void *, void *, void *);
typedef HRESULT(STDMETHODCALLTYPE *DofTexDesc_t)(void *, UINT, FxSurfDesc8 *);
typedef HRESULT(STDMETHODCALLTYPE *DofTexSurf_t)(void *, UINT, void **);
enum { DOFVT_IMGSURF = 27, DOFVT_COPYRECTS = 28, DOFVT_SETRT = 31, DOFVT_GETRT = 32, DOFVT_GETDS = 33 };
#define DOF_KEEP_MARGIN_MB 384   // under this much free address space our targets are freed while the effect is Off

// ---------------------------------------------------------------- settings and state
static volatile LONG g_dofMode = DOF_OFF;   // [ScreenEffects] DepthOfField
static volatile LONG g_dofStr = DOFS_MEDIUM;  // [ScreenEffects] DofStrength (v3.45 QS345: Medium = v3.44's Low, the default)
static LONG g_snapDofMode, g_snapDofStr;    // as Options opened
// v3.71 DF371 (Codex Sol I04): the two rows. g_dofMode / g_dofStr above are now their legacy mirror (DofRowsLegacy: the old
// keys kept in step for a rollback, the log lines); every reader of the effect takes its phase's row (DofPhaseStr)
static volatile LONG g_dofPlay, g_dofCut;   // [ScreenEffects] DofPlay / DofCutscene: 0 Off, 1 .. 4 Low .. Ultra (dof_sim.h kDofRowName)
static LONG g_snapDofPlay, g_snapDofCut;    // as Options opened
static int g_dofFeather = DOF_FEATHER_DEF;  // v3.71 DF371: hidden [ScreenEffects] DofFeather (1 = v3.70.1's hard steps, 2 .. 8)
static void *g_dofDither;                   // v3.71 DF371: the 4 x 4 dither (MANAGED A8R8G8B8; made once, freed with our targets)
static int g_dofDitherBad;                  // v3.71 DF371: it could not be made on this device (the feather off: hard steps)
static void *g_fogNoise;                    // v3.81 F2: Complex Fog's 256 x 256 noise (MANAGED A8R8G8B8; made once a device, freed with our targets)
static int g_fogNoiseBad;                   // v3.81 F2: it could not be made on this device (Complex draws as Simple, logged once)
static DWORD g_fogScatPs;                   // v3.81 F2: Fog Scatter's bright-pass shader (0 = not made)
static int g_dofPrevOn = 1;                 // hidden [ScreenEffects] DofPreview (0: the page has no preview)
static int g_dofSpiritKeep;                 // v3.59 DF359: hidden [ScreenEffects] DofSpirit=1: blur before Spirit Vision (v3.58)
static int g_dofCutDemo;                    // v3.64 DP364: hidden [ScreenEffects] DofCutDemo=1: Cut-scenes blurs the DoF page's preview (v3.62)
static int g_dofSpiritSeen;                 // v3.59 DF359: the first frame kept out of Spirit Vision was logged
static int g_dofProbeOn = 1;                // hidden [ScreenEffects] DofProbe (0: no depth probe, every room on)
static int g_dofLogN;                       // hidden [ScreenEffects] DofLog=1: the next 120 drawn frames logged in detail
static int g_dofOn;                         // the frame hook and the reset chain are ours
static int g_dofRows;                       // v3.44 DF344: our two rows are on the Screen Effects page
static int g_dofRow0 = -1;                  // v3.44 DF344: the page row of the first (Depth of Field)
static int g_dofFailed;                     // off for the session
static const DWORD g_dofGridFn = 0x55DD80;  // the light count the hooked call made
static DWORD g_dofResetNext = 0x401000;     // the reset call's target before us
static void *g_dofDev;
static DWORD g_dofPs;                       // the 4-tap mean shader (0 = not made)
static int g_dofDsMode;                     // our targets' depth: 0 not tried, 1 none, 2 the game's
typedef struct { void *tex, *surf; int w, h; DWORD fmt; } DofRt;
static DofRt g_dofFull, g_dofLv[DOF_LEVELS + 1], g_dofUp, g_dofBand;  // g_dofLv[1..3]: half, quarter, eighth
static unsigned g_dofVram;
static int g_dofRtFails;
static volatile LONG g_dofIn;               // re-entry guard
static LARGE_INTEGER g_dofQf;
// the focus
static float g_dofF;                        // the smoothed focus (view units)
static int g_dofFocusSrc = -1;
static LONGLONG g_dofLastT;
// the pause's copies for the page: taken in the capture frame
static int g_dofCapOk, g_dofBandOk, g_dofBandCard, g_dofBandW, g_dofBandH;
static LONG g_dofCapFrame = -2;
static LONG g_dofCapSeen = -3;             // the latest capture frame ([0x12E3E2C] == 1) seen in play
static float g_dofCapF;
static int g_dofModeWas = -1, g_dofWhyWas = -1;  // the preview's last logged mode
// per room
static DWORD g_dofRoom = 0xFFFFFFFFu;
static int GtFadeLiveNow(void);             // v3.69 DF369: teleport.inc (a fade is live this frame)
static int g_dofGpuNow;                     // v3.69 DF369: the budget's GPU level for this live frame (0 in the pause's preview)
static unsigned g_dofProbeFadeSkip;         // v3.69 DF369: frames the probe waited for a live Ghost Teleport fade (per room)
static int g_dofProbeState;                 // 0 pending, 1 on, 2 off in this room
static unsigned g_dofProbeNext = DOF_PROBE_AFTER;  // v3.45 RB345-01: the eligible frame of the room's next probe try
static int g_dofProbeTries;                 // v3.45 RB345-01: tries done in this room
static int g_dofProbeVerdict = DOFP_NONE;
// v3.72 DH372: the room's probe histogram (dof_sim.h DofHolesSharp: pixels with no scene depth sharp in a closed room)
static unsigned g_dofHoleHist[DOF_PROBE_N + 1], g_dofHoleN;
static int g_dofHoleProbed;                 // the histogram is this room's good read (0: unprobed: the holes sharp)
static float g_dofHoleF;                    // v3.72.1 DH3721: the focus at that read (dof_sim.h DofHoleWallW)
static int g_dofHoles = DOF_HOLES_DEF;      // hidden [ScreenEffects] DofHoles (0 v3.71, 1 Auto, 2 always sharp)
// v3.72.2 DH3722: the walls' own depth (dof_sim.h DofHoleFillWhy; the capture hook, the fill and the view below DofHolesText)
static int g_dofHoleFill = DOF_HF_DEF;      // hidden [ScreenEffects] DofHoleFill (0 off = v3.72.1, 1 Auto, 2 every probed room with holes)
static int g_dofHoleFillRef = DOF_HF_REF_DEF;  // hidden [ScreenEffects] DofHoleFillRef (the redraw's alpha test reference)
static int g_dofView;                       // hidden [ScreenEffects] DofView (0 off, 1 the codes, 2 the fill's masks; a test aid)
static float g_dofViewHoleW;                // DofView's log line: this frame's holeW and the hole quad's code (-1: not marked)
static int g_dofViewHoleCode = -1;
static volatile LONG g_dofHfSeq = 1;        // stepped after every frame hook and at a device reset: a capture is this frame's when equal
static volatile LONG g_dofHfWant;           // the frame hook asks the next room draw for a capture (DoF on, the fill not off)
static int g_fogWantsFill;                  // v3.81 F1: the fog's gate drew (or eased) last frame: the capture is wanted for it too
static LONG g_dofHfDoneFrame = -1;          // v3.81 F1: the frame (g_fxFrame) whose fill already ran before the fog (DofFrame skips its own)
static int g_dofHfSite, g_dofHfFault;       // 00422CF0 is ours; the fill faulted (off for the session)
static int g_dofHfReprobe;                  // per room: the first filled frame's re-probe (0 pending, 1 done)
static unsigned g_dofHfFilled;              // per room: frames filled
static int g_dofRbBad;                      // v3.61 DF361: the probe's read back gave wrong pixels this session (DOFP_BADREAD)
static int g_dofHfUnprobed = DOF_HF_UNPROBED_DEF;  // v3.77 DU377: hidden [ScreenEffects] DofHoleFillUnprobed (dof_sim.h DofHfUnprobedOk)
static int g_dofHfUnprobedNow;              // v3.77 DU377: this frame's fill decision took the unprobed branch
static unsigned g_dofEligible, g_dofDrawn, g_dofSceneFoc;
static unsigned g_dofCloseFoc;              // v3.52 FX352: frames drawn with the player close to the camera (this room)
static int g_dofCapClose;                   // v3.52 FX352: the pause's copy was taken with a close player (the far side only)
static int g_dofCloseSeen;                  // v3.52 FX352: this room's first close shot was logged
static int g_dofDeepSeen;                   // v3.70.1 DF3701: this room's first far-focus frame was logged
// v3.74 FR374: the "Around Player" focus radius (hidden prototype; dof_sim.h DofRadPlan; the marking DofRadMark)
static int g_dofRad;                        // hidden [ScreenEffects] DofRadius (0 = v3.73's path exactly, 1 the radius rule with far cameras)
static int g_dofRadInKey, g_dofRadOutKey;   // hidden DofRadiusInner / DofRadiusOuter as read (0 = the Normal preset's)
static float g_dofRadIn = 130.0f, g_dofRadOut = 420.0f;  // the radii in use (DofRadPick)
static float g_dofRadT;                     // the eased weight (0 the depth rule .. 1 the radius rule)
static int g_dofRadSnap = 1;                // the weight snaps at the next frame (a new room, the first frame)
static float g_dofRadNow;                   // this frame's weight for DofDrawFrame (0: the pause's capture, the preview, DofRadius=0)
static int g_dofRadSph = -1;                // spheres drawn in the last frame (-1 none: the depth rule alone)
static int g_dofRadSeen;                    // this room's first frame with the radius rule was logged
// v3.77 DU377: the radius marking's facts for that first frame's diagnostic line (recorded only while g_dofRadSeen is 0)
static HRESULT g_dofRadHr[DOF_SIDE_N];      // each sphere's draw result (S_FALSE: not projected, not drawn)
static int g_dofRadTop, g_dofRadDrawnN;     // the outermost code written everywhere; spheres drawn
static float g_dofRadBox[6];                // sphere 1 (outermost): screen x0 x1 y0 y1, z min max (backwards: max = nearest)
static float g_dofCtr[3];                   // her body's centre this frame (DofPlayer: half her figure above her feet)
static int g_dofCtrOk;
static DofTally g_dofTally;                 // v3.44 DF344: each asked / skipped frame's reason in this room
static double g_dofMs;
static float g_dofMsMax, g_dofFMin, g_dofFMax;
static int g_dofFirstLogged;
#define DOF_NONE_YET 60  // v3.61 DF361: a room asked this many frames with none drawn yet this session: its line is always written

// ---------------------------------------------------------------- texts and the rows (v3.44 DF344: on the Screen Effects page)
// v3.71 DF371: In Play / In Cutscenes (was DFM_MODE_L, DFM_STR_L, DFM_MODE_D, DFM_NA, DFM_STR_D, DFM_V0 + 3, DFM_S0 + 4): the
// labels, the session-off line, the five values, the four value lines (Low .. Ultra; Off shows the row's own line,
// MSG_V53 + OLT_DOF_PLAY_D / OLT_DOF_CUT_D). MSG_DOF0 + 0 .. 11 of DoF's own 32 (no new block: DofText answers them all)
enum { DFM_PLAY_L, DFM_CUT_L, DFM_NA, DFM_R0, DFM_VD0 = DFM_R0 + DOF_ROW_N, DFM_N = DFM_VD0 + DOF_ROW_N - 1 };
static BYTE g_txtDof[DFM_N][72];
static DWORD g_dofRowIds[DOF_ROW_N];
typedef char DofTextsFit[DFM_N <= MSG_PP0 - MSG_DOF0 ? 1 : -1];  // v3.43: the MSG_DOF0 block (32 ids)
static const BYTE *DofText(int id)
{
    return id >= MSG_DOF0 && id < MSG_DOF0 + DFM_N ? g_txtDof[id - MSG_DOF0] : g_txtDof[DFM_NA];
}
static void DofTexts(void)
{
    // v3.71 DF371: the rows' words (layout_data.py's dof page, DRAFT; both rows share the value words and lines)
    static const char *const kVal[DOF_ROW_N] = { OLW_DOF_IN_PLAY_V_OFF, OLW_DOF_IN_PLAY_V_LOW, OLW_DOF_IN_PLAY_V_MEDIUM,
                                                 OLW_DOF_IN_PLAY_V_HIGH, OLW_DOF_IN_PLAY_V_ULTRA };
    static const char *const kLine[DOF_ROW_N - 1] = { OLW_DOF_IN_PLAY_VD_LOW, OLW_DOF_IN_PLAY_VD_MEDIUM, OLW_DOF_IN_PLAY_VD_HIGH,
                                                      OLW_DOF_IN_PLAY_VD_ULTRA };
    int v;
    Encode(g_txtDof[DFM_PLAY_L], 72, OLW_DOF_IN_PLAY_L);
    Encode(g_txtDof[DFM_CUT_L], 72, OLW_DOF_IN_CUTSCENES_L);
    Encode(g_txtDof[DFM_NA], 72, OLW_OFF_SESSION);
    for (v = 0; v < DOF_ROW_N; ++v) {
        Encode(g_txtDof[DFM_R0 + v], 72, kVal[v]);
        g_dofRowIds[v] = MSG_DOF0 + DFM_R0 + v;
        if (v) Encode(g_txtDof[DFM_VD0 + v - 1], 72, kLine[v - 1]);
    }
}
static int g_dofStrMarked;  // v3.45 QS345-03: the DofStrengthV marker is on disk (read at the start or written since)
// v3.71 DF371: the legacy DofStrength written (was DofSetStr: the same order and logs)
static void DofWriteStr(int v)
{
    if (v < 0 || v >= DOFS_N) return;
    if (!g_iniFallback) {  // v3.45 RB345-02 / QS345-03: the order by DofStrWriteOrder: whatever fails, the ini left
        // on disk reads with the meaning it had (a v3.45 "Low" is never on disk without the marker, nor the marker over a
        // legacy "Low"); a failure keeps the choice for this session and is logged
        static volatile LONG s_q;
        const int order = DofStrWriteOrder(v, g_dofStrMarked);
        const char *fail = NULL;
        if (order == DOFW_VALUE) {
            if (!WritePrivateProfileStringA("ScreenEffects", "DofStrength", kDofStrName[v], g_iniPath)) fail = "the value";
        } else if (order == DOFW_VALUE_MARK) {
            if (!WritePrivateProfileStringA("ScreenEffects", "DofStrength", kDofStrName[v], g_iniPath)) fail = "the value";
            else if (WritePrivateProfileStringA("ScreenEffects", "DofStrengthV", DOF_STR_MARK_S, g_iniPath)) g_dofStrMarked = 1;  // v3.59 DF359: 359
        } else if (!WritePrivateProfileStringA("ScreenEffects", "DofStrengthV", DOF_STR_MARK_S, g_iniPath)) {  // v3.59 DF359: 359
            fail = "the marker DofStrengthV (the value not written)";
        } else if (!WritePrivateProfileStringA("ScreenEffects", "DofStrength", kDofStrName[v], g_iniPath)) {
            const BOOL back = WritePrivateProfileStringA("ScreenEffects", "DofStrengthV", NULL, g_iniPath);  // taken back
            fail = back ? "the value (the marker taken back)" : "the value, and the marker could not be taken back";
        } else {
            g_dofStrMarked = 1;
        }
        if (fail && LogQuota(&s_q, 5))
            Log("depth of field: [ScreenEffects] DofStrength=%s: %s could not be written to SH4Refined.ini (error %lu): it "
                "applies for this session only", kDofStrName[v], fail, GetLastError());
    }
}
// v3.71 DF371: a row set (which 0 = In Play, 1 = In Cutscenes); save = written with the legacy keys kept in step
static void DofSetRow(int which, int v, int save)
{
    int mode, str;
    if (!DofRowOk(v) || which < 0 || which > 1) return;
    InterlockedExchange(which ? &g_dofCut : &g_dofPlay, v);
    DofRowsLegacy((int)g_dofPlay, (int)g_dofCut, (int)g_dofStr, &mode, &str);
    if (save && !g_iniFallback) {
        static volatile LONG s_q;
        if (!WritePrivateProfileStringA("ScreenEffects", which ? "DofCutscene" : "DofPlay", kDofRowName[v], g_iniPath) && LogQuota(&s_q, 5))
            Log("depth of field: [ScreenEffects] %s=%s could not be written to SH4Refined.ini (error %lu): it applies for this session only",
                which ? "DofCutscene" : "DofPlay", kDofRowName[v], GetLastError());
        if (mode != (int)g_dofMode) WritePrivateProfileStringA("ScreenEffects", "DepthOfField", kDofModeName[mode], g_iniPath);
        if (str != (int)g_dofStr) DofWriteStr(str);
    }
    InterlockedExchange(&g_dofMode, mode);
    InterlockedExchange(&g_dofStr, str);
    if (g_dofLogN >= 0 && GetPrivateProfileIntA("ScreenEffects", "DofLog", 0, g_iniPath)) g_dofLogN = 120;
    LogV("depth of field: DepthOfField %s (Strength %s): In Play %s, In Cutscenes %s%s", kDofModeName[mode], kDofStrName[str],  // (logcheck DOF_SET)
         kDofRowName[(int)g_dofPlay], kDofRowName[(int)g_dofCut], g_dofFailed ? " (off this session: nothing is drawn)" : "");
}
// the legacy mirror (the room line, the skip lines: DepthOfField / DofStrength as kept in step for a rollback)
static int DofModeGet(void) { return (int)g_dofMode >= 0 && (int)g_dofMode < DOF_MODE_N ? (int)g_dofMode : 0; }
static int DofStrGet(void) { return (int)g_dofStr >= 0 && (int)g_dofStr < DOFS_N ? (int)g_dofStr : 0; }
static int __cdecl DofPlayGet(void) { return DofRowOk((int)g_dofPlay) ? (int)g_dofPlay : 0; }
static int __cdecl DofCutGet(void) { return DofRowOk((int)g_dofCut) ? (int)g_dofCut : 0; }
static int __cdecl DofPlayIn(BYTE *cfg, int count)
{
    const int v = StepValue(DofPlayGet(), count);
    (void)cfg;
    if (v >= 0) DofSetRow(0, v, 1);
    return 0;
}
static int __cdecl DofCutIn(BYTE *cfg, int count)
{
    const int v = StepValue(DofCutGet(), count);
    (void)cfg;
    if (v >= 0) DofSetRow(1, v, 1);
    return 0;
}
static int DofPreviewable(void) { return g_dofPrevOn && g_fxPrevHook; }  // v3.44 DF344: the Screen Effects page's backdrop hook
// v3.71 DF371: Off = the row's own line (what it does), Low .. Ultra their value lines (the old Strength lines)
static int DofRowDesc(int v, int olt)
{
    if (g_dofFailed) return MSG_DOF0 + DFM_NA;
    return v > 0 && v < DOF_ROW_N ? MSG_DOF0 + DFM_VD0 + v - 1 : MSG_V53 + olt;
}
static int __cdecl DofPlayDesc(void) { return DofRowDesc(DofPlayGet(), OLT_DOF_PLAY_D); }
static int __cdecl DofCutDesc(void) { return DofRowDesc(DofCutGet(), OLT_DOF_CUT_D); }
// v3.44 DF344: sh4windowmod.c (the Screen Effects page's table, after the post rows): our two rows at `rows` (7 DWORDs
// each), the page's row `row0` for the first; returns how many (0: depth of field not installed)
// v3.71 DF371: In Play, In Cutscenes (layout.inc: OLS_DOF = DofPlayIn, OLS_BLUR = DofCutIn)
static int DofBuildRows(DWORD *rows, int row0)
{
    g_dofRows = 0, g_dofRow0 = -1;
    if (!g_dofOn) return 0;
    DofTexts();
    FillRow(rows, DofPlayIn, DofPlayGet, g_dofRowIds, DOF_ROW_N, MSG_DOF0 + DFM_PLAY_L, DofPlayDesc);
    FillRow(rows + 7, DofCutIn, DofCutGet, g_dofRowIds, DOF_ROW_N, MSG_DOF0 + DFM_CUT_L, DofCutDesc);
    g_dofRows = 1, g_dofRow0 = row0;
    LogV("depth of field: its rows are on the Screen Effects page (rows %d and %d: In Play, In Cutscenes)", row0, row0 + 1);
    return 2;
}
// v3.44 DF344: v3.43's separate page is gone (its rows are on Screen Effects; Option 3's Hide Icon is stock again). The
// shared call sites in sh4windowmod.c stay (no-ops) so the merge touches as little as possible.
static int DofRowWanted(void) { return 0; }
static void DofRowInstall(DWORD *row) { (void)row; }
static int DofMenuOn(void) { return 0; }
static void DofMenuOff(const char *why) { (void)why; }
static void DofBuildPage(const DWORD *stockRows) { (void)stockRows; }
static volatile LONG g_fogRow[4];  // v3.80 E4 (defined with the fog's rows, below)
static LONG g_snapFog[4];
static void DofSnapshot(void)  // v3.71 DF371: the rows (was mode, strength); v3.80 E4: + the fog's four
{
    int r;
    g_snapDofPlay = g_dofPlay, g_snapDofCut = g_dofCut;
    for (r = 0; r < 4; ++r) g_snapFog[r] = g_fogRow[r];
}
static int DofChanged(void)
{
    return g_snapOn && ((g_dofRows && (g_dofPlay != g_snapDofPlay || g_dofCut != g_snapDofCut)) || g_fogRow[0] != g_snapFog[0] ||
                        g_fogRow[1] != g_snapFog[1] || g_fogRow[2] != g_snapFog[2] || g_fogRow[3] != g_snapFog[3]);
}
static int DofRowChanged(int row)  // row 0 = In Play, 1 = In Cutscenes
{
    if (!g_snapOn || !g_dofRows) return 0;
    return row == 0 ? g_dofPlay != g_snapDofPlay : row == 1 ? g_dofCut != g_snapDofCut : 0;
}
// v3.44 DF344: the Screen Effects page's row `row`: -1 = not one of ours, else 1 changed / 0 not
static int DofFxRowChanged(int row)
{
    if (!g_dofRows || g_dofRow0 < 0 || row < g_dofRow0 || row > g_dofRow0 + 1) return -1;
    return DofRowChanged(row - g_dofRow0);
}
static void FogSetRow(int r, int v, int save);  // v3.80 E4 (below)
static void DofDiscard(void)
{
    int r;
    if (g_snapOn && g_dofPlay != g_snapDofPlay) DofSetRow(0, (int)g_snapDofPlay, 1);
    if (g_snapOn && g_dofCut != g_snapDofCut) DofSetRow(1, (int)g_snapDofCut, 1);
    for (r = 0; r < 4; ++r) FogSetRow(r, (int)g_snapFog[r], 1);  // v3.80 E4 (a row not changed: FogSetRow writes nothing)
}

// ---------------------------------------------------------------- v3.80 E4: the fog's four rows (Effects > Environment since v3.83; was Depth of Field)
// Fog / Fog Density / Fog Colour / Fog Scatter ([ScreenEffects] Fog, FogDensity, FogColour, FogScatter; fog_sim.h). Built by
// layout.inc OlSrcNew (no origin page: OLS_FOG .. OLS_FOGSCAT); the three lower rows grey while Fog is Off (look.inc LkRowGrey
// asks FogLkGrey: inert, a press buzzes, the line says "Needs Fog on."). The words are the layout data's (ol_words.h), pooled
// by layout.inc's Ol4Add. The fog itself: FogFrame (below DofFrame).
#include "fog_sim.h"
static int Ol4Add(const char *s);  // layout.inc: the layout's text pool
static volatile LONG g_fogRow[4] = { FOG_DEF, FOGD_DEF, FOGC_DEF, FOGS_DEF };  // Fog, Density, Colour, Scatter
static const int kFogRowN[4] = { FOG_N, FOGD_N, FOGC_N, FOGS_N };
static const char *const *const kFogRowWords[4] = { kFogName, kFogDenName, kFogColName, kFogScatName };
static const char *const kFogRowKey[4] = { "Fog", "FogDensity", "FogColour", "FogScatter" };
static DWORD g_fogIds[4][FOGC_N], g_fogLineIds[4][FOGC_N], g_fogRowD[4], g_fogGreyId, g_fogNaId, g_fogSpiritId;
static int g_fogIdsMade;
static int g_fogRoomOff;  // v3.80 E4: this room's depth probe turned the fog off (Fog's line: "Not available in this room.")
static int FogRowGet(int r);
static int FogOffNow(void) { return FogRowGet(0) == FOG_OFF; }  // v3.82 fix MENU-01 (fxrows.inc: Fog Style)
static int FogGreyLine(void);
static int FogRowGet(int r) { const int v = (int)g_fogRow[r]; return v >= 0 && v < kFogRowN[r] ? v : 0; }
static void FogIdsMake(void)
{
    static const char *const kV[4][FOGC_N] = {
        { OLW_SETUP_FOG_V_OFF, OLW_SETUP_FOG_V_LOW, OLW_SETUP_FOG_V_MEDIUM, OLW_SETUP_FOG_V_HIGH, OLW_SETUP_FOG_V_ULTRA, OLW_SETUP_FOG_V_THICK },  // v3.81.1: + Thick (v3.81.0 showed an empty value)
        { OLW_SETUP_FOG_DENSITY_V_LOW, OLW_SETUP_FOG_DENSITY_V_MEDIUM, OLW_SETUP_FOG_DENSITY_V_HIGH, OLW_SETUP_FOG_DENSITY_V_VERY_HIGH, OLW_SETUP_FOG_DENSITY_V_CLOSEST },  // v3.81.1: + Very High, Closest
        { OLW_SETUP_FOG_COLOUR_V_WORLD, OLW_SETUP_FOG_COLOUR_V_GREY, OLW_SETUP_FOG_COLOUR_V_WHITE, OLW_SETUP_FOG_COLOUR_V_BLACK,
          OLW_SETUP_FOG_COLOUR_V_BROWN, OLW_SETUP_FOG_COLOUR_V_GREEN, OLW_SETUP_FOG_COLOUR_V_BLUE, OLW_SETUP_FOG_COLOUR_V_RED },
        { OLW_SETUP_FOG_SCATTER_V_OFF, OLW_SETUP_FOG_SCATTER_V_LOW, OLW_SETUP_FOG_SCATTER_V_HIGH } };
    static const char *const kL[4][FOGC_N] = {  // the value lines (NULL: the row's own line; Colour: World only, as Blood Colour)
        { OLW_SETUP_FOG_VD_OFF, OLW_SETUP_FOG_VD_LOW, OLW_SETUP_FOG_VD_MEDIUM, OLW_SETUP_FOG_VD_HIGH, OLW_SETUP_FOG_VD_ULTRA, OLW_SETUP_FOG_VD_THICK },
        { OLW_SETUP_FOG_DENSITY_VD_LOW, OLW_SETUP_FOG_DENSITY_VD_MEDIUM, OLW_SETUP_FOG_DENSITY_VD_HIGH, OLW_SETUP_FOG_DENSITY_VD_VERY_HIGH, OLW_SETUP_FOG_DENSITY_VD_CLOSEST },
        { OLW_SETUP_FOG_COLOUR_VD_WORLD },
        { OLW_SETUP_FOG_SCATTER_VD_OFF, OLW_SETUP_FOG_SCATTER_VD_LOW, OLW_SETUP_FOG_SCATTER_VD_HIGH } };
    static const char *const kD[4] = { OLW_SETUP_FOG_D, OLW_SETUP_FOG_DENSITY_D, OLW_SETUP_FOG_COLOUR_D, OLW_SETUP_FOG_SCATTER_D };
    int r, v;
    if (g_fogIdsMade) return;
    for (r = 0; r < 4; ++r) {
        g_fogRowD[r] = (DWORD)Ol4Add(kD[r]);
        for (v = 0; v < kFogRowN[r]; ++v) {
            g_fogIds[r][v] = (DWORD)Ol4Add(kV[r][v] ? kV[r][v] : kFogRowWords[r][v]);  // v3.81.1: a value without a menu word shows its ini word, never an empty field
            g_fogLineIds[r][v] = kL[r][v] ? (DWORD)Ol4Add(kL[r][v]) : g_fogRowD[r];
        }
    }
    g_fogGreyId = (DWORD)Ol4Add(OLW_DOF_FOG_GREY);
    g_fogNaId = (DWORD)Ol4Add(OLW_DOF_FOG_NA_ROOM);
    g_fogSpiritId = (DWORD)Ol4Add(OLW_PP_NOT_SPIRIT);  // v3.80 E4b: "Not with Spirit Vision." (the Lens rows' existing line)
    g_fogIdsMade = 1;
}
static int FogGreyLine(void) { FogIdsMake(); return (int)g_fogGreyId; }
static void FogSetRow(int r, int v, int save)
{
    if (r < 0 || r > 3 || v < 0 || v >= kFogRowN[r] || v == FogRowGet(r)) return;
    InterlockedExchange(&g_fogRow[r], v);
    if (save && !g_iniFallback) {
        static volatile LONG s_q;
        if (!WritePrivateProfileStringA("ScreenEffects", kFogRowKey[r], kFogRowWords[r][v], g_iniPath) && LogQuota(&s_q, 5))
            Log("fog: [ScreenEffects] %s=%s could not be written to SH4Refined.ini (error %lu): it applies for this session only",
                kFogRowKey[r], kFogRowWords[r][v], GetLastError());
    }
    LogV("fog: Fog %s, Density %s, Colour %s, Scatter %s", kFogName[FogRowGet(0)], kFogDenName[FogRowGet(1)],  // (logcheck FOG_SET)
         kFogColName[FogRowGet(2)], kFogScatName[FogRowGet(3)]);
}
static int FogRowIn(int r)
{
    int v;
    if (r > 0 && FogRowGet(0) == FOG_OFF) return GreyRowBuzz();  // grey while Fog is Off: the key does nothing (a buzz a press)
    v = StepValue(FogRowGet(r), kFogRowN[r]);
    if (v >= 0) FogSetRow(r, v, 1);
    return 0;
}
static int FogSpecNow(void);  // (below, with the fog's frame)
static int FogRowDesc(int r)
{
    const int v = FogRowGet(r);
    FogIdsMake();
    if (r > 0 && FogRowGet(0) == FOG_OFF) return (int)g_fogGreyId;
    if (r == 0 && v != FOG_OFF && FogSpecNow() == FOGX_SPIRIT && FxrFogStyle() != FXR_STYLE_COMPLEX)  // v3.81 F2: Complex draws there
        return (int)g_fogSpiritId;  // v3.80 E4b: no (Simple) fog under Spirit Vision
    if (r == 0 && v != FOG_OFF && g_fogRoomOff) return (int)g_fogNaId;  // the depth probe turned it off in this room (logged)
    return (int)g_fogLineIds[r][v];
}
#define FOG_ROWFN(n) \
    static int __cdecl FogIn##n(BYTE *c, int k) { (void)c; (void)k; return FogRowIn(n); } \
    static int __cdecl FogGet##n(void) { return FogRowGet(n); } \
    static int __cdecl FogDesc##n(void) { return FogRowDesc(n); }
FOG_ROWFN(0) FOG_ROWFN(1) FOG_ROWFN(2) FOG_ROWFN(3)
static const void *const kFogIn[4] = { FogIn0, FogIn1, FogIn2, FogIn3 };
// layout.inc OlSrcNew: row r (0 Fog .. 3 Scatter) into the page's record r7 (7 DWORDs), label = its text id
static void FogFillRow(int r, DWORD *r7, int label)
{
    static const void *const kGet[4] = { FogGet0, FogGet1, FogGet2, FogGet3 };
    static const void *const kDesc[4] = { FogDesc0, FogDesc1, FogDesc2, FogDesc3 };
    FogIdsMake();
    FillRow(r7, kFogIn[r], kGet[r], g_fogIds[r], kFogRowN[r], label, kDesc[r]);
}
static int FogRowChanged(int r) { return g_snapOn && (unsigned)r < 4u && g_fogRow[r] != g_snapFog[r]; }
// look.inc LkRowGrey: Fog Density / Colour / Scatter on the page shown while Fog is Off
static int FogLkGrey(int page, int row)
{
    const DWORD *t;
    if (FogRowGet(0) != FOG_OFF || (unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    t = g_lpTable[page] + 7 * row;
    return t[0] == (DWORD)(ULONG_PTR)FogIn1 || t[0] == (DWORD)(ULONG_PTR)FogIn2 || t[0] == (DWORD)(ULONG_PTR)FogIn3 ||
           t[0] == (DWORD)(ULONG_PTR)FxrIn1;  // v3.82 fix MENU-01: + Fog Style
}
static void FogReadIni(void)
{
    int r;
    for (r = 0; r < 4; ++r) {
        char b[32];
        int v;
        IniStr("ScreenEffects", kFogRowKey[r], b, sizeof b);
        v = FogParseWord(b, kFogRowWords[r], kFogRowN[r]);
        if (v < 0) {
            static const int kDef[4] = { FOG_DEF, FOGD_DEF, FOGC_DEF, FOGS_DEF };
            if (b[0]) Log("fog: [ScreenEffects] %s=%s is not a value: %s", kFogRowKey[r], b, kFogRowWords[r][kDef[r]]);
            v = kDef[r];
        }
        g_fogRow[r] = v;
    }
    Log("fog: Fog %s, Density %s, Colour %s, Scatter %s", kFogName[FogRowGet(0)], kFogDenName[FogRowGet(1)],
        kFogColName[FogRowGet(2)], kFogScatName[FogRowGet(3)]);
}

// ---------------------------------------------------------------- render targets (DEFAULT pool, game thread)
static float DofMb(unsigned b) { return (float)b / (1024.0f * 1024.0f); }
static void DofRtFree(DofRt *r)
{
    const unsigned b = (unsigned)r->w * (unsigned)r->h * 4u;
    if (r->surf) ((Release_t)VT(r->surf, VT_RELEASE))(r->surf);
    if (r->tex) ((Release_t)VT(r->tex, VT_RELEASE))(r->tex);
    if (r->tex) g_dofVram = g_dofVram >= b ? g_dofVram - b : 0;
    memset(r, 0, sizeof *r);
}
static int DofRtMake(void *dev, DofRt *r, int w, int h, DWORD fmt, const char *what)
{
    HRESULT hr;
    if (r->tex && r->w == w && r->h == h && r->fmt == fmt) return 1;
    DofRtFree(r);
    hr = ((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, (UINT)w, (UINT)h, 1, 1 /*RENDERTARGET*/, fmt, 0 /*DEFAULT*/, &r->tex);
    if (FAILED(hr) || !r->tex) {
        r->tex = NULL;
        Log("depth of field: a %dx%d render target (%s, format %lu) could not be made (hr %08lX)", w, h, what, fmt, (unsigned long)hr);
        return 0;
    }
    hr = ((DofTexSurf_t)VT(r->tex, 15))(r->tex, 0, &r->surf);
    if (FAILED(hr) || !r->surf) {
        r->surf = NULL;
        ((Release_t)VT(r->tex, VT_RELEASE))(r->tex);
        r->tex = NULL;
        Log("depth of field: the %s render target's surface could not be read (hr %08lX)", what, (unsigned long)hr);
        return 0;
    }
    r->w = w, r->h = h, r->fmt = fmt;
    g_dofVram += (unsigned)w * (unsigned)h * 4u;
    LogV("depth of field: render target made: %s %dx%d (%.1f MB; ours now %.1f MB)", what, w, h, DofMb((unsigned)w * (unsigned)h * 4u),
         DofMb(g_dofVram));
    return 1;
}
static void DofFreeAll(const char *why)
{
    const unsigned had = g_dofVram;
    int k, n = (g_dofFull.tex != NULL) + (g_dofUp.tex != NULL) + (g_dofBand.tex != NULL);
    for (k = 1; k <= DOF_LEVELS; ++k) n += g_dofLv[k].tex != NULL, DofRtFree(&g_dofLv[k]);
    DofRtFree(&g_dofFull), DofRtFree(&g_dofUp), DofRtFree(&g_dofBand);
    if (g_dofDither) ((Release_t)VT(g_dofDither, VT_RELEASE))(g_dofDither), g_dofDither = NULL;  // v3.71 DF371: made again when needed
    if (g_fogNoise) ((Release_t)VT(g_fogNoise, VT_RELEASE))(g_fogNoise), g_fogNoise = NULL;  // v3.81 F2: made again when needed
    g_dofCapOk = g_dofBandOk = g_dofBandCard = 0;
    g_dofCapFrame = -2;
    if (n) LogV("depth of field: %s: %d render target(s) released (%.1f MB)", why, n, DofMb(had));
}
static void DofForget(void)
{
    memset(&g_dofFull, 0, sizeof g_dofFull), memset(g_dofLv, 0, sizeof g_dofLv), memset(&g_dofUp, 0, sizeof g_dofUp);
    memset(&g_dofBand, 0, sizeof g_dofBand);
    g_dofDither = NULL, g_dofDitherBad = 0;  // v3.71 DF371 (a new device: tried again)
    g_fogNoise = NULL, g_fogNoiseBad = 0;    // v3.81 F2 (the same)
    g_dofVram = 0, g_dofCapOk = g_dofBandOk = g_dofBandCard = 0, g_dofCapFrame = -2;
}
static void DofFreeOld(const char *why)  // our targets of an older device: released (guarded: forgotten if already gone)
{
    __try {
        DofFreeAll(why);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_logged;
        if (!s_logged++) LogAnomaly("depth of field", "releasing the render targets of an older Direct3D device faulted: forgotten (logged once)");
        DofForget();
    }
}
// 0x402E0D, chained: the device reset 0x402CD0 is about to release its own DEFAULT objects and Reset
static void *g_dofSurfDev;  // v3.61 V361-002: declared here (DofSurfaces' cache, below) so the reset can forget it
static void __cdecl DofBeforeReset(void)
{
    g_dofSurfDev = NULL;  // v3.61 V361-002: a Reset may keep the device pointer but change the back-buffer / depth-stencil formats: check them again
    InterlockedIncrement(&g_dofHfSeq);  // v3.72.2 DH3722: a capture taken before a reset is never filled (its mesh buffers may be gone)
    __try {
        if (g_dofDev == DEV) DofFreeAll("device reset");
        else DofFreeOld("device reset (targets of an older device)");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_logged;
        if (!s_logged++) LogAnomaly("depth of field", "releasing our render targets before a device reset faulted (logged once)");
    }
}
static __declspec(naked) void hkDofBeforeReset(void)  // 402E0D: the call found there (shadows.inc's, or 401000) after ours
{
    __asm {
        pushad
        pushfd
        call DofBeforeReset
        popfd
        popad
        jmp dword ptr [g_dofResetNext]
    }
}
static void DofDevCheck(void *dev)
{
    if (dev == g_dofDev) return;
    if (g_dofDev) {
        LogV("depth of field: a new Direct3D device (%p): our objects are made again", dev);
        DofFreeOld("a new Direct3D device");
    }
    g_dofDev = dev;
    DofForget();
    g_dofPs = 0;
    g_fogScatPs = 0;  // v3.81 F2
    g_dofDsMode = 0;
}
static int DofVaMarginMb(void)
{
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof ms;
    return GlobalMemoryStatusEx(&ms) ? (int)(ms.ullAvailVirtual >> 20) : 0;
}

// ---------------------------------------------------------------- the shader (ps.1.1): the mean of 4 bilinear taps, c0 = 0.5
static const DWORD kPsDofTap4[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2), PS_TEX(3),
    I_LRP, D_R(0), S_C(0), S_T(0), S_T(1),
    I_LRP, D_R(1), S_C(0), S_T(2), S_T(3),
    I_LRP, D_R(0), S_C(0), S_R(0), S_R(1),
    PS_END };
// v3.81 F2: kPsFogScat (Fog Scatter's bright pass) is in fog_sim.h (its native test lints it)
// v3.44 CS344-LINT-1: the start-up lint (post.inc PpInstall calls it) checks every Refined pixel shader stream against
// the forms proven through GOG's translator (post_sim.h PsLint): the screen filters and post effects (screenfx.inc
// kFxPsCode; Noir is never made), the shadow coverage / down / composite (shadows.inc, shadows_sim.h kShCompPs) and this
// 4-tap mean. Defined here, after the last of them; a new shader stream belongs in kMore.
static void RfShaderLint(void)
{
    static const struct { const DWORD *code; const char *name; } kMore[] = {
        { kPsShNorm, "shadow coverage" }, { kPsShDown, "shadow down" }, { kShCompPs, "shadow composite" },
        { kPsDofTap4, "depth of field 4-tap" }, { kPsFogScat, "fog scatter bright pass" } };
    const int nScreen = FXT_N - 2, nAll = nScreen + (int)(sizeof kMore / sizeof kMore[0]);  // (FXT_NONE, FXT_NOIR not made)
    char bad[400];
    int t, n = 0, nBad = 0, at, r;
    const char *why, *name;
    bad[0] = 0;
    for (t = FXT_NONE + 1; t < FXT_N + (int)(sizeof kMore / sizeof kMore[0]); ++t) {
        const DWORD *code;
        if (t == FXT_NOIR) continue;
        code = t < FXT_N ? kFxPsCode[t] : kMore[t - FXT_N].code;
        name = t < FXT_N ? kFxPsName[t] : kMore[t - FXT_N].name;
        if (!PsLint(code, 64, &at, &why)) continue;
        ++nBad;
        if (n >= (int)sizeof bad - 1) continue;  // (the count still says how many)
        r = _snprintf_s(bad + n, sizeof bad - n, _TRUNCATE, "%s%s (instruction %d: %s)", n ? ", " : "", name, at, why);
        n = r < 0 ? (int)sizeof bad - 1 : n + r;
    }
    if (nBad)
        LogAnomaly("post", "%d of %d Refined pixel shaders use forms not proven through GOG's translator (they may draw nothing): %s",
                   nBad, nAll, bad);
    else
        LogV("shaders: all %d Refined pixel shaders (%d screen filters / post effects, 3 shadow, 1 depth of field, 1 fog scatter) use proven ps.1.1 "
             "forms only (PsLint; Noir is never made)", nAll, nScreen);
}
static int DofShader(void *dev)
{
    HRESULT hr;
    if (g_dofPs) return 1;
    hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kPsDofTap4, &g_dofPs);
    if (FAILED(hr) || !g_dofPs) {
        g_dofPs = 0;
        Log("depth of field: CreatePixelShader (4-tap mean) failed (hr %08lX)", (unsigned long)hr);
        return 0;
    }
    Log("depth of field: 4-tap shader made (ps.1.1, handle %lu, device %p)", g_dofPs, dev);
    return 1;
}
// v3.81 F2: Fog Scatter's bright-pass shader (made once a device, as the 4-tap one)
static int FogScatShader(void *dev)
{
    HRESULT hr;
    if (g_fogScatPs) return 1;
    hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kPsFogScat, &g_fogScatPs);
    if (FAILED(hr) || !g_fogScatPs) {
        g_fogScatPs = 0;
        Log("fog: CreatePixelShader (Fog Scatter's bright pass) failed (hr %08lX)", (unsigned long)hr);
        return 0;
    }
    LogV("fog: Fog Scatter's bright-pass shader made (ps.1.1, handle %lu)", g_fogScatPs);
    return 1;
}
// v3.47 DF347: the blend draws' shader: screenfx.inc's kPsPpUp (bloom's up-step: the 4-tap mean, alpha = c2.a; proven
// live since v3.43 and linted at start). 0 = not made on this device: the composite falls back to whole levels.
static int g_dofBlendWas = -1;  // the last state logged (-1 none)
static int DofBlend(void *dev)
{
    const int ok = FxShader(dev, FXT_PPUP) && g_fxPs[FXT_PPUP] != 0;
    if (ok != g_dofBlendWas) {
        if (!ok) Log("depth of field: the blend shader (bloom's up-step) could not be made: the blur steps by whole levels here (not eased in)");
        else if (g_dofBlendWas == 0) Log("depth of field: the blend shader is there again: the blur eases in");
        g_dofBlendWas = ok;
    }
    return ok;
}
static void DofPsc(void *dev, DWORD reg, float r, float g, float b, float a)
{
    const float v[4] = { r, g, b, a };
    ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, reg, (void *)v, 1);
}

// ---------------------------------------------------------------- drawing helpers
static void DofRs(void *dev, DWORD s, DWORD v) { ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, s, v); }
// a quad with 4 texture coordinate sets (FVF 0x444) over [xa, xa + wq] x [ya, ya + hq] (u, v 0..1 over it), clipped to
// x in [cx0, cx1); tap k = base + (-+du, -+dv)
static HRESULT DofQuad4(void *dev, float xa, float ya, float wq, float hq, float cx0, float cx1, float du, float dv)
{
    static const float kS[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    const float x0 = xa > cx0 ? xa : cx0, x1 = xa + wq < cx1 ? xa + wq : cx1;
    FxVtx4 q[4];
    int m, k;
    if (!(x1 > x0) || !(wq > 0.0f) || !(hq > 0.0f)) return S_OK;
    for (m = 0; m < 4; ++m) {
        const float x = (m & 1) ? x1 : x0, y = (m & 2) ? ya + hq : ya;
        q[m].x = x, q[m].y = y, q[m].z = 0.0f, q[m].rhw = 1.0f, q[m].c = 0xFFFFFFFFu;
        for (k = 0; k < 4; ++k) {
            q[m].t[k][0] = (x - xa) / wq + kS[k][0] * du;
            q[m].t[k][1] = (y - ya) / hq + kS[k][1] * dv;
        }
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, q, sizeof(FxVtx4));
}
// a screen quad (FVF 0x144) at depth z, colour c, u v 0..1 over the whole screen [0, w) x [0, h), clipped to [cx0, cx1)
static HRESULT DofQuadZ(void *dev, float w, float h, float z, DWORD c, float cx0, float cx1)
{
    const float x0 = cx0 > 0.0f ? cx0 : 0.0f, x1 = cx1 < w ? cx1 : w;
    SpVtx q[4];
    int m;
    if (!(x1 > x0)) return S_OK;
    for (m = 0; m < 4; ++m) {
        const float x = (m & 1) ? x1 : x0, y = (m & 2) ? h : 0.0f;
        q[m].x = x - 0.5f, q[m].y = y - 0.5f, q[m].z = z, q[m].rhw = 1.0f, q[m].c = c;
        q[m].u = x / w, q[m].v = y / h;
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, q, sizeof(SpVtx));
}
static void DofTex4(void *dev, void *tex)
{
    int s;
    for (s = 0; s < 4; ++s) ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, (DWORD)s, tex);
}
static void DofPsc0(void *dev)
{
    static const float kHalf[4] = { 0.5f, 0.5f, 0.5f, 0.5f };
    ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, (void *)kHalf, 1);
}
// one of our targets (no depth buffer; the game's if the wrapper refuses none), its whole area as the viewport
static int DofTarget(void *dev, const DofRt *r, void *gameDs)
{
    Viewport8 vp;
    HRESULT hr = E_FAIL;
    if (g_dofDsMode != 2) {
        hr = ((DofSetRT_t)VT(dev, DOFVT_SETRT))(dev, r->surf, NULL);
        if (SUCCEEDED(hr) && !g_dofDsMode) g_dofDsMode = 1, LogV("depth of field: our render targets are drawn without a depth buffer");
    }
    if (FAILED(hr) && g_dofDsMode != 1 && gameDs) {
        const HRESULT h2 = ((DofSetRT_t)VT(dev, DOFVT_SETRT))(dev, r->surf, gameDs);
        if (SUCCEEDED(h2) && !g_dofDsMode)
            LogV("depth of field: no depth buffer refused (hr %08lX): our render targets use the game's (Z and stencil off)", (unsigned long)hr);
        if (SUCCEEDED(h2)) g_dofDsMode = 2;
        hr = h2;
    }
    if (FAILED(hr)) return 0;
    vp.x = vp.y = 0, vp.w = (DWORD)r->w, vp.h = (DWORD)r->h, vp.minZ = 0.0f, vp.maxZ = 1.0f;
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &vp);
    return 1;
}
static int DofTargetBack(void *dev, void *rt, void *ds, const Viewport8 *vp)
{
    const HRESULT hr = ((DofSetRT_t)VT(dev, DOFVT_SETRT))(dev, rt, ds);
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)vp);
    if (FAILED(hr)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5)) LogAnomaly("depth of field", "the game's render target could not be set back (hr %08lX)", (unsigned long)hr);
        return 0;
    }
    return 1;
}
static const char *const kDofLvName[DOF_LEVELS + 1] = { "", "half size", "quarter size", "eighth size" };
// the chain's targets for a w x h screen (format fmt): 1 = all there
static int DofChainReady(void *dev, int w, int h, DWORD fmt)
{
    int k;
    if (!DofRtMake(dev, &g_dofFull, w, h, fmt, "the scene copy")) return 0;
    for (k = 1; k <= DOF_LEVELS; ++k)
        if (!DofRtMake(dev, &g_dofLv[k], DofLevelDim(w, k), DofLevelDim(h, k), 21 /*A8R8G8B8*/, kDofLvName[k])) return 0;
    return DofRtMake(dev, &g_dofUp, DofLevelDim(w, 2), DofLevelDim(h, 2), 21, "the eighth's quarter-size step");
}
// down (4 x 4 box: taps at +-1 source texel) from src into dst, or up (tent: taps at +-0.5 source texel)
static int DofPass(void *dev, const DofRt *dst, void *srcTex, int srcW, int srcH, int up, void *gameDs)
{
    const float k = up ? 0.5f : 1.0f;
    if (!DofTarget(dev, dst, gameDs)) return 0;
    FxBase(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0xF);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_dofPs);
    DofPsc0(dev);
    DofTex4(dev, srcTex);
    return SUCCEEDED(DofQuad4(dev, -0.5f, -0.5f, (float)dst->w, (float)dst->h, -1e9f, 1e9f, k / (float)srcW, k / (float)srcH));
}
// the blur chain from g_dofFull (already holding the picture): 1 = done. The caller saved every state and its target.
static int DofRunChain(void *dev, void *gameDs)
{
    if (!DofPass(dev, &g_dofLv[1], g_dofFull.tex, g_dofFull.w, g_dofFull.h, 0, gameDs)) return 0;
    if (!DofPass(dev, &g_dofLv[2], g_dofLv[1].tex, g_dofLv[1].w, g_dofLv[1].h, 0, gameDs)) return 0;
    if (!DofPass(dev, &g_dofLv[3], g_dofLv[2].tex, g_dofLv[2].w, g_dofLv[2].h, 0, gameDs)) return 0;
    return DofPass(dev, &g_dofUp, g_dofLv[3].tex, g_dofLv[3].w, g_dofLv[3].h, 1, gameDs);
}
// the texture a level is composed from (level 3: its quarter-size step)
static const DofRt *DofLevelRt(int level) { return level == 3 ? &g_dofUp : level >= 1 && level <= 2 ? &g_dofLv[level] : NULL; }

// the stencil states we touch (STENCILFAIL .. STENCILWRITEMASK) and the alpha test's reference / function
static const DWORD kDofRs[] = { 53, 54, 55, 56, 57, 58, 59, 24 /*ALPHAREF*/, 25 /*ALPHAFUNC*/ };
#define DOF_NRS ((int)(sizeof kDofRs / sizeof kDofRs[0]))
static int DofSaveRs(void *dev, DWORD *v)
{
    int i;
    for (i = 0; i < DOF_NRS; ++i)
        if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kDofRs[i], &v[i]))) return 0;
    return 1;
}
static void DofRestoreRs(void *dev, const DWORD *v)
{
    int i;
    for (i = 0; i < DOF_NRS; ++i) DofRs(dev, kDofRs[i], v[i]);
}
// untextured, no shader: stage 0 = the diffuse colour and alpha
static void DofFlatStates(void *dev)
{
    FxBase(dev);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
}
// the top four stencil bits cleared over [cx0, cx1) (the game's low bits kept: write mask)
static int DofStencilClean(void *dev, float w, float h, float cx0, float cx1)
{
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, 8 /*ALWAYS*/);
    DofRs(dev, 53 /*STENCILFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 54 /*STENCILZFAIL*/, 1);
    DofRs(dev, 55 /*STENCILPASS*/, 2 /*ZERO*/);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    return SUCCEEDED(DofQuadZ(dev, w, h, 0.0f, 0, cx0, cx1));
}
// DF343-001: once a stencil write may have happened, the top bits are cleared on every exit (dof_sim.h DofStGuard):
// DofStArm before the first write (the rectangle and the full-target viewport to clean with), DofStDisarm on every
// exit path (success, a failed draw, the fault handlers), on the target the marking ran on, before the state goes back
static DofStGuard g_dofSt;
static float g_dofStW, g_dofStH, g_dofStX0, g_dofStX1;
static Viewport8 g_dofStVp;
static void DofStArm(const Viewport8 *vp, float w, float h, float cx0, float cx1)
{
    g_dofStVp = *vp, g_dofStW = w, g_dofStH = h, g_dofStX0 = cx0, g_dofStX1 = cx1;
    DofStBegin(&g_dofSt);
}
static int DofStDisarm(void *dev)  // 1 = clean (or nothing to clean)
{
    if (!DofStEnd(&g_dofSt)) return 1;  // (disarmed first: a fault inside the cleanup does not run it again)
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_dofStVp);
    if (DofStencilClean(dev, g_dofStW, g_dofStH, g_dofStX0, g_dofStX1)) return 1;
    {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("depth of field", "the stencil cleanup draw failed: our top stencil bits may stay this frame");
    }
    return 0;
}
// v3.71 DF371: the depth feather's dither, a 4 x 4 A8R8G8B8 texture in the MANAGED pool (it survives a device reset; made
// once a device, freed with our targets): alpha = dof_sim.h DofBayerAlpha(rank), colour black. 0 = not there (hard steps).
static int DofDitherTex(void *dev)
{
    void *t = NULL;
    struct { int pitch; BYTE *bits; } lr;
    HRESULT hr;
    int x, y;
    if (g_dofDither) return 1;
    if (g_dofDitherBad) return 0;
    hr = ((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, 4, 4, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &t);
    if (SUCCEEDED(hr) && t && FAILED(hr = ((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) ((Release_t)VT(t, VT_RELEASE))(t), t = NULL;
    if (FAILED(hr) || !t) {
        g_dofDitherBad = 1;
        Log("depth of field: the depth feather's 4 x 4 dither texture could not be made (hr %08lX): hard steps on this device "
            "(v3.70.1's look)", (unsigned long)hr);
        return 0;
    }
    for (y = 0; y < 4; ++y) {
        DWORD *row = (DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch);
        for (x = 0; x < 4; ++x) row[x] = (DWORD)DofBayerAlpha(kDofBayer4[x + 4 * y]) << 24;
    }
    ((SpUnlock_t)VT(t, 17))(t, 0);
    g_dofDither = t;
    LogV("depth of field: the depth feather's dither made (4 x 4, managed; %d sub-steps a slice)", g_dofFeather);
    return 1;
}
// v3.81 F2: Complex Fog's noise (fog_sim.h FogNoiseFill, seeded: the same texture every run), 256 x 256 A8R8G8B8 in the MANAGED
// pool (made once a device, freed with our targets, so made again after a reset): alpha = the noise, colour white. 0 = not there
static int FogNoiseTex(void *dev)
{
    void *t = NULL;
    struct { int pitch; BYTE *bits; } lr;
    HRESULT hr;
    BYTE *buf;
    int x, y;
    if (g_fogNoise) return 1;
    if (g_fogNoiseBad) return 0;
    buf = (BYTE *)HeapAlloc(GetProcessHeap(), 0, FOG_NOISE_N * FOG_NOISE_N * (1 + sizeof(float)));
    if (!buf) {
        g_fogNoiseBad = 1;
        Log("fog: Complex Fog's noise could not be made (no memory for its 320 KB work area): Complex draws as Simple on this device");
        return 0;
    }
    FogNoiseFill(FOG_NOISE_SEED, buf, (float *)(void *)(buf + FOG_NOISE_N * FOG_NOISE_N));
    hr = ((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, FOG_NOISE_N, FOG_NOISE_N, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &t);
    if (SUCCEEDED(hr) && t && FAILED(hr = ((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) ((Release_t)VT(t, VT_RELEASE))(t), t = NULL;
    if (FAILED(hr) || !t) {
        HeapFree(GetProcessHeap(), 0, buf);
        g_fogNoiseBad = 1;
        Log("fog: Complex Fog's 256 x 256 noise texture could not be made (hr %08lX): Complex draws as Simple on this device",
            (unsigned long)hr);
        return 0;
    }
    for (y = 0; y < FOG_NOISE_N; ++y) {
        DWORD *row = (DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch);
        for (x = 0; x < FOG_NOISE_N; ++x) row[x] = (DWORD)buf[x + y * FOG_NOISE_N] << 24 | 0xFFFFFFu;
    }
    ((SpUnlock_t)VT(t, 17))(t, 0);
    HeapFree(GetProcessHeap(), 0, buf);
    g_fogNoise = t;
    LogV("fog: Complex Fog's noise made (256 x 256, managed, 256 KB)");
    return 1;
}
// v3.81 F2: a screen quad (FVF 0x444) at depth z, u v 0..1 over the whole screen, its four taps at (-+du, -+dv): Fog Scatter
static HRESULT FogQuad4Z(void *dev, float w, float h, float z, float du, float dv)
{
    static const float kS[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
    FxVtx4 q[4];
    int m, k;
    for (m = 0; m < 4; ++m) {
        const float x = (m & 1) ? w : 0.0f, y = (m & 2) ? h : 0.0f;
        q[m].x = x - 0.5f, q[m].y = y - 0.5f, q[m].z = z, q[m].rhw = 1.0f, q[m].c = 0xFFFFFFFFu;
        for (k = 0; k < 4; ++k) q[m].t[k][0] = x / w + kS[k][0] * du, q[m].t[k][1] = y / h + kS[k][1] * dv;
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, q, sizeof(FxVtx4));
}
// v3.81 F2: Complex Fog's per-frame inputs (FogFrame): the horizon and each slice's two noise offsets
typedef struct {
    float yh;                            // the horizon's screen height (0 top .. 1 bottom)
    int gs;                              // the ground's side (+1 below, -1 above, 0 none: a flat band)
    float off[FOG_SLICES_MAX][2][2];     // slice i, stage 0 / 1: u, v
} FogCplxFrameT;
// v3.81 F2: slice i of n as one strip of FOG_CPLX_ROWS rows at depth z (ONE draw call, as Simple's quad): vertex alpha = b8 x
// the band (fog_sim.h FogCplxVtxA: never above b8), two texture coordinate sets for the noise stages
static HRESULT FogCplxStrip(void *dev, float w, float h, float z, unsigned char b8, DWORD rgb, const FogCplxFrameT *cf, int i, int n)
{
    FxVtx4 q[2 * (FOG_CPLX_ROWS + 1)];
    const float rep0 = FogCplxRep(i, n, 0), rep1 = FogCplxRep(i, n, 1);
    int r, e;
    for (r = 0; r <= FOG_CPLX_ROWS; ++r) {
        const float yf = (float)r / (float)FOG_CPLX_ROWS;
        const DWORD c = (DWORD)FogCplxVtxA(b8, FogCplxBand(yf, cf->yh, cf->gs)) << 24 | (rgb & 0xFFFFFFu);
        for (e = 0; e < 2; ++e) {
            FxVtx4 *v = &q[2 * r + e];
            const float x = e ? w : 0.0f;
            v->x = x - 0.5f, v->y = yf * h - 0.5f, v->z = z, v->rhw = 1.0f, v->c = c;
            v->t[0][0] = x / h * rep0 + cf->off[i][0][0], v->t[0][1] = yf * rep0 + cf->off[i][0][1];
            v->t[1][0] = x / h * rep1 + cf->off[i][1][0], v->t[1][1] = yf * rep1 + cf->off[i][1][1];
            v->t[2][0] = v->t[2][1] = v->t[3][0] = v->t[3][1] = 0.0f;
        }
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2 * FOG_CPLX_ROWS, q, sizeof(FxVtx4));
}
// v3.81 F2: the noise stages on (fixed function: stage 0 colour = diffuse, alpha = noise x diffuse; stage 1 alpha x noise,
// WRAP, LINEAR; stage 2 stays off from FxBase) / off again (Simple's flat states: stage 0 = the diffuse colour and alpha).
// Every state here is in FxSave's lists (put back by DofCtxRestore)
static void FogCplxStates(void *dev, int on)
{
    int st;
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, on ? 0x444 : 0x144);
    for (st = 0; st < 2; ++st) {
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, (DWORD)st, on ? g_fogNoise : NULL);
        if (on) {
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 2 /*COLORARG1*/, st ? 1 /*CURRENT*/ : 0 /*DIFFUSE*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 4 /*ALPHAOP*/, 4 /*MODULATE*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 6 /*ALPHAARG2*/, st ? 1 /*CURRENT*/ : 0 /*DIFFUSE*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 11 /*TEXCOORDINDEX*/, (DWORD)st);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 13 /*ADDRESSU*/, 1 /*WRAP*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 14 /*ADDRESSV*/, 1 /*WRAP*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 16 /*MAGFILTER*/, 2 /*LINEAR*/);
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, (DWORD)st, 17 /*MINFILTER*/, 2 /*LINEAR*/);
        }
    }
    if (!on) {
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 13 /*ADDRESSU*/, 3 /*CLAMP*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 14 /*ADDRESSV*/, 3 /*CLAMP*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1 /*COLOROP*/, 1 /*DISABLE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 4 /*ALPHAOP*/, 1 /*DISABLE*/);
    }
}
// v3.71 DF371: a screen quad at depth z whose texture coordinates tile the dither once every 4 pixels (u = x / 4, v = y / 4:
// pixel p samples texel p mod 4 under point sampling and WRAP)
static HRESULT DofQuadZT(void *dev, float w, float h, float z)
{
    SpVtx q[4];
    int m;
    for (m = 0; m < 4; ++m) {
        const float x = (m & 1) ? w : 0.0f, y = (m & 2) ? h : 0.0f;
        q[m].x = x - 0.5f, q[m].y = y - 0.5f, q[m].z = z, q[m].rhw = 1.0f, q[m].c = 0;
        q[m].u = x / 4.0f, q[m].v = y / 4.0f;
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, q, sizeof(SpVtx));
}
// the slices of one side of a plan into the stencil of the current target (the back buffer and the game's depth)
// v3.47 DF347: one side at a time (far: ZFUNC GREATER, near: LESS; each side's codes 1..15)
// v3.71 DF371: fs = the side's feather (dof_sim.h DofFeatherSide; NULL or D 1: v3.70.1's one quad a slice, no alpha test):
// each slice's sub-quads from the focus outwards, each alpha-tested (LESS) against the dither at its DofFeatherRef (the last
// one untested). Colour writes stay off (stencil only), as the slices.
// v3.72 DH372: holeZ in (0, 1) (the far side only; 0 = none): one more quad at the depth of view DOF_HOLE_W, ZFUNC GREATER,
// stencil REPLACE with ref 0, after the slices and with the alpha test off: the pixels with no scene depth (behind every
// slice) get code 0 = sharp (dof_sim.h DofHolesSharp says when). Real depth beyond DOF_HOLE_W gets it too (a closed room has none).
// v3.72.1 DH3721: holeW = the walls' view depth (dof_sim.h DofHoleWallW; 0 = sharp, as v3.72.0): the hole quad writes the code a
// pixel at that depth gets (DofHoleCode), so the holes blur as the drapes beside them in every camera.
// v3.74 FR374: raise = the radius frame (DofDrawSides with spheres): the stencil already holds the radius codes, each slice only
// raises a code (STENCILFUNC GREATER: ref > stored, on our four bits: STENCILMASK), so a pixel keeps the larger of the radius
// code and the depth code (dof_sim.h DofEmulateRaise); a slice whose code is 0 is not drawn; the hole quad still overrides
// (STENCILFUNC ALWAYS: the holes keep today's code). raise 0: every call exactly as v3.73.
static int DofMark(void *dev, const DofSideT *pl, int side, float w, float h, const DofFeatherSl *fs, int D, float holeZ, float holeW,
                   int raise)
{
    int i, k, ok = 1;
    const int dither = fs && D > 1 && DofDitherTex(dev);
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, raise ? 5 /*GREATER*/ : 8 /*ALWAYS*/);
    if (raise) DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);  // v3.74 FR374 (the game's low bits out of the test)
    DofRs(dev, 53 /*STENCILFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 54 /*STENCILZFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 55 /*STENCILPASS*/, 3 /*REPLACE*/);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 23 /*ZFUNC*/, side == DOF_NEAR ? 2 /*LESS*/ : 5 /*GREATER*/);  // v3.47 DF347: per side
    if (dither) {  // v3.71 DF371: stage 0 = the dither's alpha (point, WRAP); the alpha test per sub-quad
        FxSampler(dev, g_dofDither, 1, 1);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
        DofRs(dev, 25 /*ALPHAFUNC*/, 2 /*LESS*/);
    }
    for (i = 0; i < pl->n && ok; ++i) {
        const DofSlice *s = &pl->s[i];
        if (raise && s->code <= 0) continue;  // v3.74 FR374 (raising to 0 changes nothing)
        DofRs(dev, 57 /*STENCILREF*/, (DWORD)s->code << DOF_STENCIL_SHIFT);
        if (!dither) {
            ok = SUCCEEDED(DofQuadZ(dev, w, h, s->z, 0, -1e9f, 1e9f));
            continue;
        }
        for (k = 0; k < fs[i].m && ok; ++k) {
            const unsigned ref = DofFeatherRef(fs[i].j[k], D);
            DofRs(dev, 15 /*ALPHATESTENABLE*/, ref ? 1u : 0u);
            if (ref) DofRs(dev, 24 /*ALPHAREF*/, ref);
            ok = SUCCEEDED(DofQuadZT(dev, w, h, fs[i].z[k]));
        }
    }
    if (dither) DofRs(dev, 15 /*ALPHATESTENABLE*/, 0);
    if (ok && side == DOF_FAR && holeZ > 0.0f && holeZ < 1.0f) {  // v3.72 DH372: the holes' quad (ZFUNC is GREATER for the far side)
        DofRs(dev, 15 /*ALPHATESTENABLE*/, 0);
        if (raise) DofRs(dev, 56 /*STENCILFUNC*/, 8 /*ALWAYS*/);  // v3.74 FR374: the holes' code overrides, as today
        DofRs(dev, 57 /*STENCILREF*/, (DWORD)DofHoleCode(pl, holeW) << DOF_STENCIL_SHIFT);  // v3.72.1 DH3721 (was 0)
        ok = SUCCEEDED(DofQuadZ(dev, w, h, holeZ, 0, -1e9f, 1e9f));
    }
    return ok;
}
// v3.47 DF347: one side's composite (dof_sim.h DofComposeOps) over [cx0, cx1): each whole level opaque from the first
// code that reaches it (STENCILFUNC LESSEQUAL: ref <= stored), then the next level blended over each code between two
// levels at its fraction (EQUAL; kPsPpUp, SRCALPHA / INVSRCALPHA, alpha = c2.a). blend 0: whole levels only.
static int DofCompose(void *dev, const DofSideT *sd, int strength, int side, int blend, float w, float h, float cx0, float cx1, int *draws)
{
    DofOp op[DOF_OPS_MAX];
    const int n = DofComposeOps(sd, strength, side, blend, op);
    int i, ok = 1, mode = -1;
    FxBase(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);
    DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444);
    DofPsc0(dev);
    for (i = 0; i < n && ok; ++i) {
        const DofRt *r = DofLevelRt(op[i].level);
        const int blendOp = op[i].a < 1.0f;
        if (!r || !r->tex) continue;
        if (blendOp != mode) {  // the opaque draws first, then the blended ones (DofComposeOps' order)
            mode = blendOp;
            ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, blendOp ? g_fxPs[FXT_PPUP] : g_dofPs);
            DofRs(dev, 27 /*ALPHABLENDENABLE*/, (DWORD)blendOp);
            if (blendOp) {
                DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
                DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
                DofPsc(dev, 1, 1.0f, 1.0f, 1.0f, 0.0f);  // kPsPpUp: the mean x (1, 1, 1, 0) + (0, 0, 0, a)
            }
        }
        if (blendOp) DofPsc(dev, 2, 0.0f, 0.0f, 0.0f, op[i].a);
        DofRs(dev, 56 /*STENCILFUNC*/, op[i].func == DOFC_FROM ? 4 /*LESSEQUAL*/ : 3 /*EQUAL*/);
        DofRs(dev, 57 /*STENCILREF*/, (DWORD)op[i].code << DOF_STENCIL_SHIFT);
        DofTex4(dev, r->tex);
        ok = SUCCEEDED(DofQuad4(dev, -0.5f, -0.5f, w, h, cx0, cx1, 0.5f / (float)r->w, 0.5f / (float)r->h));
        if (draws) ++*draws;
    }
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 0);
    return ok;
}
// v3.72.2 DH3722: DofView 1 (a test aid, hidden [ScreenEffects] DofView): one side's codes as flat colours over the picture
// (dof_sim.h DofViewColor: far blue -> red, near green; code 0 untinted), each over the pixels the marking gave that code
// (STENCILFUNC EQUAL on our bits only); drawn right after the side's composite, before the bits are cleared. 1 = drawn.
// v3.74 FR374: the codes from the side's mask (was its slices: the same codes in the same rising order for a depth side, whose
// mask is exactly its slices' codes; the radius frame's codes have no slice of their own)
static int DofViewTint(void *dev, const DofSideT *s, int side, float w, float h)
{
    int code, maxCode = 0, ok = 1;
    for (code = 1; code <= DOF_SIDE_N; ++code)
        if (s->codes >> code & 1u) maxCode = code;
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
    DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, 3 /*EQUAL*/);
    DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);
    DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
    for (code = 1; code <= DOF_SIDE_N && ok; ++code) {
        if (!(s->codes >> code & 1u)) continue;  // (each code once)
        DofRs(dev, 57 /*STENCILREF*/, (DWORD)code << DOF_STENCIL_SHIFT);
        ok = SUCCEEDED(DofQuadZ(dev, w, h, 0.0f, (DWORD)DofViewColor(side, code, maxCode), -1e9f, 1e9f));
    }
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 0);
    return ok;
}
// a depth map of slices (far-type, near to far) into g_dofBand with the game's depth buffer: alpha = the code x unit
// (v3.47 DF347: a slice list; the probe's codes x 16, the pause's band index x DOF_BAND_UNIT)
// v3.72 DH372: holeZ in (0, 1) (the pause's map only; 0 = none): one last quad there with alpha holeA (the focus's index,
// dof_sim.h DofBandFocusIdx): the pixels with no scene depth are marked sharp from the map, as DofMark's hole quad does live
static int DofBandDraw(void *dev, const DofSlice *sl, int nsl, unsigned unit, void *ds, float w, float h, float holeZ, unsigned holeA)
{
    int i, ok;
    if (!ds || FAILED(((DofSetRT_t)VT(dev, DOFVT_SETRT))(dev, g_dofBand.surf, ds))) return 0;
    {
        Viewport8 vp;
        vp.x = vp.y = 0, vp.w = (DWORD)g_dofBand.w, vp.h = (DWORD)g_dofBand.h, vp.minZ = 0.0f, vp.maxZ = 1.0f;
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &vp);
    }
    ok = SUCCEEDED(((Clear_t)VT(dev, VT_CLEAR))(dev, 0, NULL, 1 /*TARGET*/, 0, 0.0f, 0));
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0xF);
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);  // (every map slice is far-type: the farthest passed wins)
    for (i = 0; i < nsl && ok; ++i) {
        const DofSlice *s = &sl[i];
        const unsigned a = (unsigned)s->code * unit;
        ok = SUCCEEDED(DofQuadZ(dev, w, h, s->z, (DWORD)(a > 255u ? 255u : a) << 24, -1e9f, 1e9f));
    }
    if (ok && holeZ > 0.0f && holeZ < 1.0f)  // v3.72 DH372
        ok = SUCCEEDED(DofQuadZ(dev, w, h, holeZ, (DWORD)(holeA > 255u ? 255u : holeA) << 24, -1e9f, 1e9f));
    return ok;
}
// the card's sample depth (the floor plane) into g_dofBand, no depth buffer
static int DofBandCardDraw(void *dev, float w, float h, void *gameDs)
{
    int i;
    if (!DofTarget(dev, &g_dofBand, gameDs)) return 0;
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0xF);
    for (i = 0; i < 128; ++i) {  // v3.47 DF347: 128 strips (was 64), each the band index of its middle
        const float y0 = h * (float)i / 128.0f, y1 = h * (float)(i + 1) / 128.0f;
        FxRect(dev, DofBandAlpha(DofCardBand(((float)i + 0.5f) / 128.0f)) << 24, 0.0f, y0, w, y1, 0, 0, 0, 0);
    }
    return 1;
}
// the stencil marked from g_dofBand (point-sampled) over [cx0, cx1): one side's codes, each by its alpha test against
// the band index (v3.47 DF347 DofBandTest: far GREATEREQUAL, near LESSEQUAL; was EQUAL per code), in the side's order
static int DofMarkFromBand(void *dev, const DofSideT *sd, int side, float w, float h, float cx0, float cx1)
{
    int c, ok = 1;
    FxBase(dev);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    FxSampler(dev, g_dofBand.tex, 0, 1);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    DofRs(dev, 15 /*ALPHATESTENABLE*/, 1);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, 8 /*ALWAYS*/);
    DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1);
    DofRs(dev, 55 /*STENCILPASS*/, 3 /*REPLACE*/);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    for (c = 0; c < sd->n && ok; ++c) {
        unsigned ref;
        const int f = DofBandTest(side, sd->s[c].g, &ref);
        if (!f) continue;  // (not in the band grid: the test keeps this from happening)
        DofRs(dev, 25 /*ALPHAFUNC*/, (DWORD)f);
        DofRs(dev, 24 /*ALPHAREF*/, ref);
        DofRs(dev, 57 /*STENCILREF*/, (DWORD)sd->s[c].code << DOF_STENCIL_SHIFT);
        ok = SUCCEEDED(DofQuadZ(dev, w, h, 0.0f, 0xFFFFFFFFu, cx0, cx1));
    }
    return ok;
}

// ---------------------------------------------------------------- the session's failure and the logs
static void DofFail(const char *why, HRESULT hr)
{
    if (g_dofFailed) return;
    g_dofFailed = 1;
    Log("depth of field: off for this session: %s (hr %08lX): nothing is drawn from now on", why, (unsigned long)hr);
}
static void DofHolesText(char *b, int n);  // v3.72 DH372 (below DofDrawFrame's helpers)
// v3.44 DF344: the room line lists every reason a frame was not drawn (and the by-design skips apart)
static void DofRoomLine(void)
{
    static int s_lines;
    char why[1024], design[512];
    if (g_dofRoom == 0xFFFFFFFFu || (!g_dofEligible && !DofTallyDesign(&g_dofTally)) || s_lines >= 300) return;
    ++s_lines;
    DofTallyText(&g_dofTally, 0, why, (int)sizeof why);
    DofTallyText(&g_dofTally, 1, design, (int)sizeof design);
    {   // v3.52 FX352: + the frames drawn with the player close to the camera (after the focus range; only when any)
        char close[64], fs[64], holes[96];
        close[0] = 0, fs[0] = 0;
        DofHolesText(holes, (int)sizeof holes);  // v3.72 DH372
        if (g_dofProbeFadeSkip) sprintf_s(fs, sizeof fs, " (waited %u frame(s) for a teleport fade)", g_dofProbeFadeSkip);
        if (g_dofCloseFoc) sprintf_s(close, sizeof close, " (the player close to the camera in %u frame(s))", g_dofCloseFoc);
        LogV("depth of field: stage %lX room %lX: drawn in %u of %u frames it was asked for (not drawn: %s; the cut-scene's own focus %u); "
             "skipped by design: %s; focus %.0f .. %.0f%s; ours %.3f ms a frame on average, %.3f at most; %s %s; probe: %s%s%s; render targets %.1f MB",
             g_dofRoom >> 16, g_dofRoom & 0xFFFF, g_dofDrawn, g_dofEligible, why, g_dofSceneFoc, design,
             g_dofDrawn ? g_dofFMin : 0.0f, g_dofDrawn ? g_dofFMax : 0.0f, close, g_dofDrawn ? g_dofMs / g_dofDrawn : 0.0, g_dofMsMax,
             kDofModeName[DofModeGet()], kDofStrName[DofStrGet()], kDofProbeName[g_dofProbeVerdict], fs, holes, DofMb(g_dofVram));
    }
    if (!g_dofFirstLogged && g_dofEligible >= DOF_NONE_YET && !g_dofDrawn) {  // v3.61 DF361: never drawn yet: always written
        static volatile LONG s_q;
        if (LogQuota(&s_q, 6))
            Log("depth of field: not drawn yet this session: stage %lX room %lX asked for it in %u frame(s), drawn in none (%s); probe: %s",
                g_dofRoom >> 16, g_dofRoom & 0xFFFF, g_dofEligible, why, kDofProbeName[g_dofProbeVerdict]);
    }
    if (g_dofEligible != DofTallyAsked(&g_dofTally)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3))
            LogAnomaly("depth of field", "stage %lX room %lX: %u asked frames but %u reasons counted", g_dofRoom >> 16, g_dofRoom & 0xFFFF,
                       g_dofEligible, DofTallyAsked(&g_dofTally));
    }
}
// v3.44 DF344: one frame's reason (the first of each kind in a room logged, at most 400 such lines a session)
static void DofNote(int why)
{
    if (DofTallyAdd(&g_dofTally, why) && g_dofRoom != 0xFFFFFFFFu) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 400))
            LogV("depth of field: stage %lX room %lX: %s: %s (DepthOfField %s)", g_dofRoom >> 16, g_dofRoom & 0xFFFF,
                 why <= DOFN_DESIGN_END ? "skipped" : "not drawn", kDofWhyNot[why], kDofModeName[DofModeGet()]);
    }
}
static void DofRoomTick(DWORD room)
{
    if (room == g_dofRoom) return;
    DofRoomLine();
    g_dofRoom = room;
    g_dofProbeState = g_dofProbeOn && !RbOff() && !g_dofRbBad ? 0 : 1;  // v3.45 RB345: no read back on this backend: on at once, unprobed
    g_dofProbeVerdict = g_dofProbeOn && RbOff() ? DOFP_NOREAD : g_dofProbeOn && g_dofRbBad ? DOFP_BADREAD : DOFP_NONE;  // v3.61 DF361: + BADREAD
    g_dofEligible = g_dofDrawn = g_dofSceneFoc = 0;
    g_dofCloseFoc = 0, g_dofCloseSeen = 0, g_dofProbeFadeSkip = 0;  // v3.52 FX352 / v3.69 DF369
    g_dofDeepSeen = 0;  // v3.70.1 DF3701
    g_dofRadSeen = 0, g_dofRadSnap = 1;  // v3.74 FR374: the weight snaps with the focus
    g_dofHfReprobe = 0, g_dofHfFilled = 0;  // v3.72.2 DH3722
    memset(g_dofHoleHist, 0, sizeof g_dofHoleHist), g_dofHoleN = 0, g_dofHoleProbed = 0, g_dofHoleF = 0.0f;  // v3.72 DH372: per room (v3.72.1: + the focus)
    g_dofProbeNext = DOF_PROBE_AFTER, g_dofProbeTries = 0;  // v3.45 RB345-01
    memset(&g_dofTally, 0, sizeof g_dofTally);
    g_dofMs = 0.0;
    g_dofMsMax = 0.0f;
    g_dofFMin = 1e9f, g_dofFMax = 0.0f;
    g_dofF = 0.0f;  // a new room: the focus snaps
}

// ---------------------------------------------------------------- the focus: the player's view depth and figure
// v3.44 DF344: 16-byte aligned (the root cause of v3.43's "never in play"): 0x55BF50's matrix multiply (Vu0MulMatrixSse)
// stores into it with movaps; unaligned, every call faulted inside DofPlayer's __try and no focus was ever found
static __declspec(align(16)) float g_dofM[16];  // world -> GS (0x55BF50), this frame
#define DOF_FIG_H 170.0f  // v3.44 DF344: her figure's height (was 900: the samples ran far above her head)
static void DofXform(const float p[3], float h[4])
{
    int j;
    for (j = 0; j < 4; ++j) h[j] = p[0] * g_dofM[j] + p[1] * g_dofM[4 + j] + p[2] * g_dofM[8 + j] + g_dofM[12 + j];
}
static int DofScreenPt(const float h[4], const Viewport8 *vp, float *x, float *y)  // screenfx.inc GvScreen's mapping
{
    float gx, gy, cx, cy;
    if (!(h[3] > 1.0f)) return 0;
    gx = h[0] / h[3], gy = h[1] / h[3];
    if (!_finite(gx) || !_finite(gy)) return 0;
    if (g_haveConsts && g_native.c2[0] != 0.0f && g_native.c2[1] != 0.0f) {
        cx = gx * g_native.c2[0] + g_native.c3[0];
        cy = gy * g_native.c2[1] + g_native.c3[1];
    } else {
        cx = (gx - 2048.0f) / 256.0f;
        cy = -(gy - 2048.0f) / 224.0f;
    }
    *x = (float)vp->x + (cx + 1.0f) * 0.5f * (float)vp->w;
    *y = (float)vp->y + (1.0f - cy) * 0.5f * (float)vp->h;
    return _finite(*x) && _finite(*y);
}
// the player's view depth (*w) and her figure on screen (feet and head points; *figOk 0 = not on screen). 1 = a depth.
static int DofPlayer(const Viewport8 *vp, float *w, float fig[2][2], int *figOk)
{
    float p[3], h[4], a[4], b[4];
    *figOk = 0;
    *w = 0.0f;
    g_dofCtrOk = 0;  // v3.74 FR374
    __try {
        memcpy(p, (const void *)0x10A0F60, 12);
        ((void(__cdecl *)(float *))0x55BF50)(g_dofM);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static volatile LONG s_q;  // v3.44 DF344: was silent (v3.43's every frame)
        if (LogQuota(&s_q, 3))
            LogAnomaly("depth of field", "reading the player's position / the camera matrix (0x55BF50, buffer %p) faulted: no focus", (void *)g_dofM);
        return 0;
    }
    if (!_finite(p[0] + p[1] + p[2])) return 0;
    DofXform(p, h);
    if (!_finite(h[3])) return 0;
    *w = h[3];
    if (g_dofRad) g_dofCtr[0] = p[0], g_dofCtr[1] = p[1], g_dofCtr[2] = p[2], g_dofCtrOk = 1;  // v3.74 FR374 (her feet until the figure says which way is up)
    {   // her figure: the feet and DOF_FIG_H along the vertical, whichever side projects above the feet (sign-agnostic)
        float q[3] = { p[0], p[1] - DOF_FIG_H, p[2] }, r[3] = { p[0], p[1] + DOF_FIG_H, p[2] };
        float fx, fy, ax, ay, bx, by;
        DofXform(q, a), DofXform(r, b);
        if (DofScreenPt(h, vp, &fx, &fy)) {
            const int oa = DofScreenPt(a, vp, &ax, &ay), ob = DofScreenPt(b, vp, &bx, &by);
            if (oa || ob) {
                const int useA = oa && (!ob || ay < by);
                fig[0][0] = fx, fig[0][1] = fy;
                fig[1][0] = useA ? ax : bx, fig[1][1] = useA ? ay : by;
                *figOk = 1;
                if (g_dofRad) g_dofCtr[1] = p[1] + (useA ? -0.5f : 0.5f) * DOF_FIG_H;  // v3.74 FR374: her body's centre
            }
        }
    }
    return 1;
}

// ---------------------------------------------------------------- the depth probe (once per room visit)
// v3.61 DF361: the read back's check (dof_sim.h DofCalOk): DOF_CAL_N patches of known codes drawn into the probe's map (its
// target and states as DofBandDraw left them), outside every grid sample. 1 = drawn (0: the map is too small for them)
static int DofCalDraw(void *dev, int w, int h)
{
    int k;
    if (!DofCalFits(w, h)) return 0;
    DofRs(dev, 7 /*ZENABLE*/, 0);
    for (k = 0; k < DOF_CAL_N; ++k) {
        const float x0 = (float)DofCalX(k);
        FxRect(dev, DofCodeAlpha(DofCalCode(k, g_dofProbeTries)) << 24, x0, 0.0f, x0 + DOF_CAL_PX, (float)DOF_CAL_PX, 0, 0, 0, 0);
    }
    return 1;
}
// the patches' codes in the locked copy (read[]); 1 = every one as drawn
static int DofCalRead(const FxLockRect8 *lr, int read[DOF_CAL_N])
{
    int k;
    for (k = 0; k < DOF_CAL_N; ++k) {
        const int x = DofCalX(k) + DOF_CAL_PX / 2, y = DOF_CAL_PX / 2;
        read[k] = (int)(*(const DWORD *)(lr->bits + (size_t)y * (size_t)lr->pitch + (size_t)x * 4u) >> 24) / 16;
    }
    return DofCalOk(read, g_dofProbeTries);
}
// v3.69 DF369 (R4 F4): the probe read back the whole 2560x1440 map (12-16 ms at 2560, 27-32 ms at 5120, once a room) for 576 grid
// samples, the figure's column and 4 test patches. Now only those pixels are copied (one 1x1 source rectangle each). If the
// test patches come back wrong that way, the same probe reads the whole map once and rectangles are not used again.
#define DOF_RECT_MAX 640
static int g_dofRectOff, g_dofRectsUsed;
static int DofProbeRects(RECT *r, int max, int w, int h, const float fig[2][2], int figOk, const Viewport8 *vp)
{
    int n = 0, gx, gy, k;
    for (gy = 0; gy < DOF_PROBE_GY; ++gy)
        for (gx = 0; gx < DOF_PROBE_GX && n < max; ++gx) {
            const int x = (int)(((float)gx + 0.5f) * (float)w / DOF_PROBE_GX), y = (int)(((float)gy + 0.5f) * (float)h / DOF_PROBE_GY);
            r[n].left = x, r[n].top = y, r[n].right = x + 1, r[n].bottom = y + 1, ++n;
        }
    for (k = 0; k < DOF_CAL_N && n < max; ++k) {
        const int x = DofCalX(k) + DOF_CAL_PX / 2, y = DOF_CAL_PX / 2;
        r[n].left = x, r[n].top = y, r[n].right = x + 1, r[n].bottom = y + 1, ++n;
    }
    if (figOk)
        for (k = 0; k < DOF_PROBE_FIG && n < max; ++k) {
            const float t = (float)k / (float)(DOF_PROBE_FIG - 1);
            const int x = (int)(fig[0][0] + (fig[1][0] - fig[0][0]) * t), y = (int)(fig[0][1] + (fig[1][1] - fig[0][1]) * t);
            if (x >= (int)vp->x && y >= (int)vp->y && x < (int)(vp->x + vp->w) && y < (int)(vp->y + vp->h) && x < w && y < h && x >= 0 && y >= 0) {
                r[n].left = x, r[n].top = y, r[n].right = x + 1, r[n].bottom = y + 1, ++n;
            }
        }
    return n;
}
static int DofProbeRun(void *dev, void *ds, int w, int h, float p22, float p32, float F, const float fig[2][2], int figOk,
                       const Viewport8 *vp)
{
    DofSliceList pl;  // v3.47 DF347: a slice list (was a plan)
    DofProbeIn in;
    RbRead rb;  // v3.45 RB345: post.inc's read back (was one CopyRects into an image surface: failed under dgVoodoo2 D3D11)
    FxLockRect8 lr;
    LARGE_INTEGER t0, t1;
    int j, verdict = DOFP_NONE, cal = 0, calRead[DOF_CAL_N] = { -1, -1, -1, -1 };  // v3.61 DF361: + the test patches
    float share = 0.0f;
    char codes[64];
    RECT rr[DOF_RECT_MAX];
    int nrr = 0, useRects = !g_dofRectOff, rectFault = 0;  // v3.69 fix 1 (R369-DOF-001): rectFault = the rectangle read faulted
    RbState keepRb;  // v3.69 fix 1 (R369-DOF-001): the read back's try counts before a rectangle try (a rectangle-only failure is not a path's failure)
    if (RbOff()) return DOFP_NOREAD;  // v3.45 RB345: no read back on this backend: no map drawn (the room line says so)
    if (g_dofRbBad) return DOFP_BADREAD;  // v3.61 DF361: the read back gave wrong pixels this session: not probed again
    if (RbUnreliable()) {  // v3.61 MERGE: a pixel check's test patches found it first (post.inc RbMarkUnreliable logged it)
        g_dofRbBad = 1;
        Log("depth of field: the read back is not trusted on this backend (a pixel check's test patches came back wrong): every room "
            "is drawn unprobed from now on");
        return DOFP_BADREAD;
    }
    memset(&rb, 0, sizeof rb);
    rb.path = -1;
    QueryPerformanceCounter(&t0);
    memset(&pl, 0, sizeof pl);
    memset(&in, 0, sizeof in);
    in.figMin = -1;
    for (j = 0; j < DOF_PROBE_N; ++j) {  // the probe's slices: fixed view depths, near to far, code j + 1
        const float z = DofDepthAt(kDofProbeW[j], p22, p32);
        if (!(z > 0.0f && z < 1.0f)) continue;
        pl.s[pl.n].code = j + 1, pl.s[pl.n].g = 0, pl.s[pl.n].w = kDofProbeW[j], pl.s[pl.n].z = z;
        ++pl.n;
    }
    if (!pl.n || !DofRtMake(dev, &g_dofBand, w, h, 21, "the depth map")) return DOFP_NONE;
    g_dofBandOk = g_dofBandCard = 0;  // (the pause's depth map, if any, is gone)
    if (!DofBandDraw(dev, pl.s, pl.n, 16u, ds, (float)w, (float)h, 0.0f, 0u)) {  // (v3.72 DH372: the probe maps the holes as they are)  // (alpha = code x 16, read back / 16)
        static int s_logged;
        if (!s_logged++) Log("depth of field: the depth probe could not draw with the game's depth buffer (multisampled?): every room on");
        return DOFP_NONE;
    }
    cal = DofCalDraw(dev, w, h);  // v3.61 DF361: the read back's test patches (DofCalOk)
    if (!cal) useRects = 0;  // (the patches are the sample copy's check)
    if (useRects) nrr = DofProbeRects(rr, DOF_RECT_MAX, w, h, fig, figOk, vp);
    memset(&in, 0, sizeof in);
    in.figMin = -1;
retryRead:
    verdict = DOFP_NONE;
    g_dofRectsUsed = useRects;
    keepRb = g_rb;
    __try {
        if (!RbBeginR(dev, g_dofBand.surf, (UINT)w, (UINT)h, &rb, "the depth probe", useRects ? rr : NULL, useRects ? (UINT)nrr : 0u)) {
            if (useRects) {  // v3.69 fix 1 (R369-DOF-001): the sample-only copy failed: rectangles off for the session, the whole map once
                g_rb = keepRb;  // (the failed rectangle tries do not count against the paths: the whole-map try below is their real test)
                useRects = 0;
                g_dofRectOff = 1;
                Log("depth of field: the depth probe's sample-only read back (%d source rectangles) failed on this backend: rectangles "
                    "are off for this session, the whole map is read", nrr);
                goto retryRead;
            }
            verdict = DOFP_NOREAD;  // v3.45 RB345: honest: nothing read (RbBegin logged the session's verdict once)
        } else if (cal && !DofCalRead(&rb.lr, calRead)) {  // v3.61 DF361: the read back gave wrong pixels: not trusted
            RbEnd(&rb);
            verdict = DOFP_BADREAD;
            if (useRects) {  // v3.69 DF369: the sample copy did not read right: the whole map once, rectangles off for the session
                useRects = 0;
                g_dofRectOff = 1;
                Log("depth of field: the depth probe's sample-only read back (%d source rectangles) gave wrong pixels on this backend: "
                    "the whole map is read, as before v3.69", nrr);
                goto retryRead;
            }
        } else {
            int gx, gy, k;
            lr = rb.lr;
            for (gy = 0; gy < DOF_PROBE_GY; ++gy)
                for (gx = 0; gx < DOF_PROBE_GX; ++gx) {
                    const int x = (int)(((float)gx + 0.5f) * (float)w / DOF_PROBE_GX), y = (int)(((float)gy + 0.5f) * (float)h / DOF_PROBE_GY);
                    const DWORD px = *(const DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch + (size_t)x * 4u);
                    const int c = (int)(px >> 24) / 16;
                    if (c >= 0 && c <= DOF_PROBE_N) ++in.hist[c], ++in.n;
                }
            if (figOk)
                for (k = 0; k < DOF_PROBE_FIG; ++k) {
                    const float t = (float)k / (float)(DOF_PROBE_FIG - 1);
                    const int x = (int)(fig[0][0] + (fig[1][0] - fig[0][0]) * t), y = (int)(fig[0][1] + (fig[1][1] - fig[0][1]) * t);
                    if (x >= (int)vp->x && y >= (int)vp->y && x < (int)(vp->x + vp->w) && y < (int)(vp->y + vp->h) && x < w && y < h && x >= 0 && y >= 0) {
                        const int c = (int)(*(const DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch + (size_t)x * 4u) >> 24) / 16;
                        if (in.figMin < 0 || c < in.figMin) in.figMin = c;
                        ++in.figN;
                    }
                }
            RbEnd(&rb);
            verdict = DofProbeVerdict(&in, F, &share);
            if (verdict == DOFP_OK || verdict == DOFP_FLAT || verdict == DOFP_PLAYER) {  // v3.72 DH372: a good read: the room's histogram
                memcpy(g_dofHoleHist, in.hist, sizeof g_dofHoleHist);
                g_dofHoleN = in.n, g_dofHoleProbed = 1, g_dofHoleF = F;  // v3.72.1 DH3721: + the focus of this read
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (rb.owned) Interp_OwnEnd();
        rb.owned = 0;
        __try {
            RbEnd(&rb);  // v3.45 RB345: unlock and release
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        verdict = DOFP_NONE;
        if (useRects) {  // v3.69 fix 1 (R369-DOF-001): a rectangle read that faulted: rectangles off for the session, the whole map once
            useRects = 0;
            g_dofRectOff = 1;
            rectFault = 1;
        }
    }
    if (rectFault) {
        Log("depth of field: the depth probe's sample-only read back (%d source rectangles) faulted on this backend: rectangles are off "
            "for this session, the whole map is read", nrr);
        rectFault = 0;
        memset(&in, 0, sizeof in);
        in.figMin = -1;
        goto retryRead;
    }
    QueryPerformanceCounter(&t1);
    if (verdict == DOFP_BADREAD && !g_dofRbBad) {  // v3.61 DF361: once a session (no room is probed again)
        char rbd[96];  // v3.61 MERGE
        g_dofRbBad = 1;
        sprintf_s(rbd, sizeof rbd, "the depth probe's test patches, %dx%d, codes %d %d %d %d read back as %d %d %d %d", w, h,
                  DofCalCode(0, g_dofProbeTries), DofCalCode(1, g_dofProbeTries), DofCalCode(2, g_dofProbeTries),
                  DofCalCode(3, g_dofProbeTries), calRead[0], calRead[1], calRead[2], calRead[3]);
        RbMarkUnreliable("the depth probe", rbd);  // v3.61 MERGE: the pixel checks are not run either
        Log("depth of field: the depth probe's read back gave wrong pixels (%dx%d via %s): test patches drawn as codes %d %d %d %d read "
            "back as %d %d %d %d: the read back is not trusted on this backend: every room is drawn unprobed from now on", w, h,
            rb.path >= 0 ? kRbPathShort[rb.path] : "?", DofCalCode(0, g_dofProbeTries), DofCalCode(1, g_dofProbeTries),
            DofCalCode(2, g_dofProbeTries), DofCalCode(3, g_dofProbeTries), calRead[0], calRead[1], calRead[2], calRead[3]);
    }
    {
        int o = 0;
        codes[0] = 0;
        for (j = 0; j <= DOF_PROBE_N && o < (int)sizeof codes - 8; ++j) o += sprintf_s(codes + o, sizeof codes - (size_t)o, "%s%u", j ? " " : "", in.hist[j]);
    }
    {
        static volatile LONG s_q;
        char holes[96];  // v3.72 DH372
        DofHolesText(holes, (int)sizeof holes);
        if (LogQuota(&s_q, 400))
            LogV("depth of field: stage %lX room %lX: depth probe (%dx%d, %u samples, %.2f ms, %s%s%s): codes %s (the largest %.0f %%); her figure "
                 "%d sample(s), nearest code %d (her depth %.0f = code %d): %s%s", g_dofRoom >> 16, g_dofRoom & 0xFFFF, w, h, in.n,
                 g_dofQf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)g_dofQf.QuadPart : 0.0,
                 rb.path >= 0 ? "read back ok via the " : "no read back", rb.path >= 0 ? kRbPathShort[rb.path] : "", g_dofRectsUsed && rb.path >= 0 ? ", the samples only" : "",  // v3.45 RB345 / v3.69 DF369
                 codes, share * 100.0f, in.figN, in.figMin, F, DofProbeCodeOf(F), kDofProbeName[verdict], holes);
    }
    return verdict;
}

// ---------------------------------------------------------------- the frame (0x4EFBCA, before the light grid)
// DF343-001b: a path's saved device state (the frame / probe: g_dofCtx; the page backdrop and preview: g_dofPv), put
// back once on every exit, the fault handlers included (dof_sim.h DofRestorePlan: target, stencil cleanup, states,
// viewport, release)
typedef struct { int saved, rsSaved; FxSaved sv; Viewport8 vp; void *rt, *ds; DWORD rs[DOF_NRS]; } DofCtx;
static DofCtx g_dofCtx, g_dofPv;
// the viewport, every FxSave state (npsc pixel constants), the stencil / alpha-test states, the target and depth-stencil
// (AddRef'd). 0 = nothing saved (the caller skips); else restore with DofCtxRestoreP on every exit.
static int DofCtxSave(void *dev, DofCtx *c, int npsc)
{
    c->saved = c->rsSaved = 0;
    c->rt = c->ds = NULL;
    if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &c->vp))) return 0;
    if (!FxSave(dev, &c->sv, npsc)) return 0;  // (FxSave logs a failed query once)
    c->saved = 1;
    c->rsSaved = DofSaveRs(dev, c->rs);
    if (!c->rsSaved) {  // v3.80 Z (Codex FOG-CTX-001): no stencil / alpha-test states saved = nothing may be changed (the probe and the
        FxRestore(dev, &c->sv);  // fog would leave them changed); FxRestore releases what FxSave took
        c->saved = 0;
        return 0;
    }
    if (FAILED(((GetSurf_t)VT(dev, DOFVT_GETRT))(dev, &c->rt)) || !c->rt) c->rt = NULL;
    if (FAILED(((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &c->ds))) c->ds = NULL;
    return 1;
}
static void DofCtxRestoreP(void *dev, DofCtx *c)
{
    DofRestoreIn f;
    int st[DOFR_N], n, i;
    void *rt = c->rt, *ds = c->ds;
    const int wasSaved = c->saved, wasRs = c->rsSaved;
    f.saved = c->saved, f.rsSaved = c->rsSaved, f.held = rt != NULL, f.dirty = g_dofSt.dirty;
    n = DofRestorePlan(&f, st);
    c->saved = c->rsSaved = 0, c->rt = c->ds = NULL;  // (cleared first: restore once, even if a step below faults)
    for (i = 0; i < n; ++i)
        switch (st[i]) {
        case DOFR_TARGET: ((DofSetRT_t)VT(dev, DOFVT_SETRT))(dev, rt, ds); break;
        case DOFR_CLEAN: DofStDisarm(dev); break;
        case DOFR_STATE:
            if (wasSaved) FxRestore(dev, &c->sv);  // (FxRestore also releases what FxSave AddRef'd: only once)
            if (wasRs) DofRestoreRs(dev, c->rs);
            break;
        case DOFR_VIEWPORT: ((Viewport_t)VT(dev, FXV_SETVP))(dev, &c->vp); break;
        case DOFR_RELEASE:
            ((Release_t)VT(rt, VT_RELEASE))(rt);
            if (ds) ((Release_t)VT(ds, VT_RELEASE))(ds);
            break;
        }
    g_dofSt.dirty = 0;  // (no target held: nothing could be cleaned)
}
static void DofCtxRestore(void *dev) { DofCtxRestoreP(dev, &g_dofCtx); }
// a fault handler's restore: guarded (a fault inside it leaves the rest undone but never loops)
static void DofCtxRescue(void *dev, DofCtx *c)
{
    __try {
        DofCtxRestoreP(dev, c);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("depth of field", "restoring the device state after a fault faulted too");
    }
    g_dofSt.dirty = 0;
}
// ---------------------------------------------------------------- v3.74 FR374: the focus radius's spheres (dof_sim.h DofRadPlan)
// A unit sphere of DOF_RAD_ST stacks (pole to pole) and DOF_RAD_SL slices: a closed convex mesh of DOF_RAD_NT triangles (a fan at
// each pole, bands between), every vertex shared exactly, so the fill rule gives each pixel inside its outline one front and one
// back fragment. Projected on the CPU every frame through this frame's world -> GS matrix g_dofM (DofPlayer's 0x55BF50 result,
// the one the focus uses: no new game call) and drawn as pretransformed vertices: x y by DofScreenPt (the figure's mapping), z =
// P22 + P32 / w (DofDepthAt; SH4's depth runs BACKWARDS: near = 1, far towards 0), rhw = 1 / w. A flat facet's z is linear in
// 1 / w, which is linear across the screen, so the rasteriser's z is the facet's own depth. 8 x 16: 224 triangles, a facet at
// most 2 % of the radius inside the sphere.
#define DOF_RAD_ST 8
#define DOF_RAD_SL 16
#define DOF_RAD_NV (2 + (DOF_RAD_ST - 1) * DOF_RAD_SL)
#define DOF_RAD_NT (2 * DOF_RAD_SL * (DOF_RAD_ST - 1))
static float g_dofRadDir[DOF_RAD_NV][3];  // the unit sphere's vertices
static WORD g_dofRadIdx[DOF_RAD_NT * 3];  // its triangles (winding unused: CULLMODE NONE, FxBase's)
static int g_dofRadMesh;
static float g_dofRadHu[DOF_RAD_NV][4];   // this frame: each direction through g_dofM's linear part (a vertex: hc + r x hu)
static float g_dofRadHc[4];               // her centre through g_dofM
static float g_dofRadP22, g_dofRadP32;
static Viewport8 g_dofRadVp;
static SpVtx g_dofRadV[DOF_RAD_NT * 3];   // one sphere's triangle list (game thread only)
static void DofRadMeshMake(void)
{
    int i, j, n = 0, t = 0;
    if (g_dofRadMesh) return;
    g_dofRadDir[0][0] = 0.0f, g_dofRadDir[0][1] = 1.0f, g_dofRadDir[0][2] = 0.0f, n = 1;
    for (i = 1; i < DOF_RAD_ST; ++i)
        for (j = 0; j < DOF_RAD_SL; ++j, ++n) {
            const float th = 3.14159265f * (float)i / (float)DOF_RAD_ST, ph = 6.28318531f * (float)j / (float)DOF_RAD_SL;
            g_dofRadDir[n][0] = sinf(th) * cosf(ph), g_dofRadDir[n][1] = cosf(th), g_dofRadDir[n][2] = sinf(th) * sinf(ph);
        }
    g_dofRadDir[n][0] = 0.0f, g_dofRadDir[n][1] = -1.0f, g_dofRadDir[n][2] = 0.0f;  // n = DOF_RAD_NV - 1
#define DOF_RAD_RING(i, j) (WORD)(1 + ((i) - 1) * DOF_RAD_SL + (j) % DOF_RAD_SL)
    for (j = 0; j < DOF_RAD_SL; ++j) {
        g_dofRadIdx[t++] = 0, g_dofRadIdx[t++] = DOF_RAD_RING(1, j + 1), g_dofRadIdx[t++] = DOF_RAD_RING(1, j);
        g_dofRadIdx[t++] = DOF_RAD_NV - 1, g_dofRadIdx[t++] = DOF_RAD_RING(DOF_RAD_ST - 1, j), g_dofRadIdx[t++] = DOF_RAD_RING(DOF_RAD_ST - 1, j + 1);
        for (i = 1; i < DOF_RAD_ST - 1; ++i) {
            g_dofRadIdx[t++] = DOF_RAD_RING(i, j), g_dofRadIdx[t++] = DOF_RAD_RING(i, j + 1), g_dofRadIdx[t++] = DOF_RAD_RING(i + 1, j);
            g_dofRadIdx[t++] = DOF_RAD_RING(i + 1, j), g_dofRadIdx[t++] = DOF_RAD_RING(i, j + 1), g_dofRadIdx[t++] = DOF_RAD_RING(i + 1, j + 1);
        }
    }
#undef DOF_RAD_RING
    g_dofRadMesh = t == DOF_RAD_NT * 3;
}
// this frame's projection of the unit sphere round her centre; 1 = every vertex of the largest sphere (rMax) lies beyond the near
// plane with a margin (a smaller sphere's lie between them and her centre: w is linear), else 0 (the depth rule alone this frame)
static int DofRadPrep(const Viewport8 *vp, float p22, float p32, float rMax)
{
    float minW = 1e30f, wNear;
    int k, j;
    DofRadMeshMake();
    if (!g_dofRadMesh || !g_dofCtrOk || !DofProjOk(p22, p32) || !(rMax > 0.0f)) return 0;
    DofXform(g_dofCtr, g_dofRadHc);
    for (k = 0; k < DOF_RAD_NV; ++k) {
        for (j = 0; j < 4; ++j)
            g_dofRadHu[k][j] = g_dofRadDir[k][0] * g_dofM[j] + g_dofRadDir[k][1] * g_dofM[4 + j] + g_dofRadDir[k][2] * g_dofM[8 + j];
        if (g_dofRadHu[k][3] < minW) minW = g_dofRadHu[k][3];
    }
    wNear = p32 / (1.0f - p22);  // the view depth where z = P22 + P32 / w reaches 1 (the near plane)
    if (!_finite(g_dofRadHc[3]) || !_finite(minW) || !(g_dofRadHc[3] + rMax * minW > wNear * 1.05f + 1.0f)) return 0;
    g_dofRadVp = *vp, g_dofRadP22 = p22, g_dofRadP32 = p32;
    return 1;
}
// sphere r's triangle list into g_dofRadV; 0 = a vertex did not project (not drawn)
static int DofRadSphere(float r)
{
    SpVtx v[DOF_RAD_NV];
    int k;
    for (k = 0; k < DOF_RAD_NV; ++k) {
        float hh[4], x, y, z;
        int j;
        for (j = 0; j < 4; ++j) hh[j] = g_dofRadHc[j] + r * g_dofRadHu[k][j];
        if (!DofScreenPt(hh, &g_dofRadVp, &x, &y)) return 0;
        z = DofDepthAt(hh[3], g_dofRadP22, g_dofRadP32);  // backwards: nearer = larger z
        if (!(z < 1.0f)) return 0;                         // (DofRadPrep keeps every vertex beyond the near plane)
        v[k].x = x - 0.5f, v[k].y = y - 0.5f, v[k].z = z > 0.0f ? z : 0.0f, v[k].rhw = 1.0f / hh[3], v[k].c = 0, v[k].u = v[k].v = 0.0f;
        // (beyond the far plane: z 0, never nearer than any scene depth, as the clipped surface would be)
    }
    for (k = 0; k < DOF_RAD_NT * 3; ++k) g_dofRadV[k] = v[g_dofRadIdx[k]];
    return 1;
}
// the radius codes into our four stencil bits of the current target (the back buffer and the game's depth): the outermost code
// everywhere (REPLACE, no depth test), then each sphere whole in one draw, ZFUNC GREATER (its surface NEARER than the scene:
// SH4's backwards depth), STENCILPASS INVERT under the write mask (its outside code XOR its inside code): a scene point between
// the front and back faces is inverted once, one in front of the sphere never, one behind it twice (dof_sim.h DofRadEmulate).
// Colour and depth writes off. Every state here is one FxSave / DofSaveRs puts back (CULLMODE stays FxBase's NONE).
static int DofRadMark(void *dev, const DofRadT *rt, float w, float h)
{
    int i, ok;
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 8 /*ALWAYS*/);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, 8 /*ALWAYS*/);
    DofRs(dev, 53 /*STENCILFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 54 /*STENCILZFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 55 /*STENCILPASS*/, 3 /*REPLACE*/);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 57 /*STENCILREF*/, (DWORD)rt->top << DOF_STENCIL_SHIFT);
    ok = SUCCEEDED(DofQuadZ(dev, w, h, 0.0f, 0, -1e9f, 1e9f));
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);  // the sphere's surface nearer than the scene (backwards depth)
    DofRs(dev, 55 /*STENCILPASS*/, 6 /*INVERT*/);
    if (!g_dofRadSeen) {  // v3.77 DU377: the diagnostic line's facts (the room's first radius frame only)
        g_dofRadTop = rt->top, g_dofRadDrawnN = 0;
        for (i = 0; i < DOF_SIDE_N; ++i) g_dofRadHr[i] = S_FALSE;
        memset(g_dofRadBox, 0, sizeof g_dofRadBox);
    }
    for (i = 0; i < rt->n && ok; ++i) {
        HRESULT hr;
        if (!rt->mask[i] || !DofRadSphere(rt->r[i])) continue;  // (a sphere that did not project: this frame's codes coarser there)
        DofRs(dev, 59 /*STENCILWRITEMASK*/, (DWORD)rt->mask[i] << DOF_STENCIL_SHIFT);
        hr = ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, DOF_RAD_NT, g_dofRadV, sizeof(SpVtx));
        ok = SUCCEEDED(hr);
        if (!g_dofRadSeen && i < DOF_SIDE_N) {  // v3.77 DU377
            g_dofRadHr[i] = hr, ++g_dofRadDrawnN;
            if (g_dofRadDrawnN == 1) {  // the first sphere drawn (the outermost that projected): its screen box and z range
                int k;
                float *b = g_dofRadBox;
                b[0] = b[2] = b[4] = 1e30f, b[1] = b[3] = b[5] = -1e30f;
                for (k = 0; k < DOF_RAD_NT * 3; ++k) {
                    const SpVtx *v = &g_dofRadV[k];
                    if (v->x < b[0]) b[0] = v->x;
                    if (v->x > b[1]) b[1] = v->x;
                    if (v->y < b[2]) b[2] = v->y;
                    if (v->y > b[3]) b[3] = v->y;
                    if (v->z < b[4]) b[4] = v->z;
                    if (v->z > b[5]) b[5] = v->z;
                }
            }
        }
    }
    DofRs(dev, 55 /*STENCILPASS*/, 3 /*REPLACE*/);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    return ok;
}
// v3.47 DF347: the stencil cleared, then each side of the plan that has slices marked (from the depth, or fromBand: from
// g_dofBand's index) and composed, the top bits cleared again between the sides. The caller armed the stencil guard
// (DofStArm) and disarms it after (the last clean). 1 = every draw went through.
// v3.71 DF371: ft = the frame's depth feather (NULL: none; the page's preview marks from its depth map)
// v3.72 DH372: holeZ = the far side's hole quad (DofMark; 0 = none; the page's preview has it in its map: DofBandDraw)
// v3.74 FR374: rad = the radius frame's spheres (NULL: v3.73's two passes exactly): one pass instead, the radius codes, the near
// slices and the far slices (each raising a code: DofMark raise), then one composite with the far side's ops over every code
// (dof_sim.h DofRadSide: both sides' codes are quarter levels on one scale), DofView's tint the same
static int DofDrawSides(void *dev, const DofPlanT *pl, int strength, int fromBand, float w, float h, int *draws, const DofFeatherT *ft,
                        float holeZ, float holeW, const DofRadT *rad)  // v3.72.1 DH3721: + holeW (DofMark)
{
    const int blend = DofBlend(dev);  // v3.70.1 DF3701: the GPU ladder's level 1 is half steps (DofDrawFrame), still blended (v3.69: whole levels)
    int sd, ok = DofStencilClean(dev, w, h, -1e9f, 1e9f), done = 0;
    if (rad && !fromBand) {  // v3.74 FR374
        DofSideT all;
        DofRadSide(pl, rad, &all);
        ok = ok && DofRadMark(dev, rad, w, h);
        if (ok && pl->side[DOF_NEAR].n)
            ok = DofMark(dev, &pl->side[DOF_NEAR], DOF_NEAR, w, h, ft ? ft->s[DOF_NEAR] : NULL, ft ? ft->D : 1, 0.0f, 0.0f, 1);
        ok = ok && DofMark(dev, &pl->side[DOF_FAR], DOF_FAR, w, h, ft ? ft->s[DOF_FAR] : NULL, ft ? ft->D : 1, holeZ, holeW, 1);
        ok = ok && DofCompose(dev, &all, strength, DOF_FAR, blend, w, h, -1e9f, 1e9f, draws);
        if (ok && g_dofView == 1) ok = DofViewTint(dev, &all, DOF_FAR, w, h);
        return ok;
    }
    for (sd = 0; sd < DOF_SIDES && ok; ++sd) {
        const DofSideT *s = &pl->side[sd];
        if (!s->n) continue;
        if (done++) ok = DofStencilClean(dev, w, h, -1e9f, 1e9f);
        ok = ok && (fromBand ? DofMarkFromBand(dev, s, sd, w, h, -1e9f, 1e9f) : DofMark(dev, s, sd, w, h, ft ? ft->s[sd] : NULL, ft ? ft->D : 1, holeZ, holeW, 0)) &&
             DofCompose(dev, s, strength, sd, blend, w, h, -1e9f, 1e9f, draws);
        if (ok && g_dofView == 1 && !fromBand) ok = DofViewTint(dev, s, sd, w, h);  // v3.72.2 DH3722: the live frame only
    }
    return ok;
}
// v3.61 DF361 (issue 11): the surfaces depth of field works on, written once a device (always): the back buffer's size and
// format, the depth-stencil's format and multisampling. 0 = refused (*fail: why): a back buffer our copy cannot take, or a
// depth-stencil known to have fewer than 8 stencil bits (our codes are its top four: nothing could be marked)
static int g_dofSurfOk = 1;  // (g_dofSurfDev is declared above DofBeforeReset: v3.61 V361-002)
static int DofSurfaces(void *dev, const FxSurfDesc8 *d, void *ds, const char **fail)
{
    FxSurfDesc8 z;
    int st;
    if (dev == g_dofSurfDev) {
        if (!g_dofSurfOk) *fail = DofBackFmtOk(d->fmt) ? "the depth buffer has fewer than 8 stencil bits" : "the back buffer's format cannot be copied";
        return g_dofSurfOk;
    }
    g_dofSurfDev = dev;
    memset(&z, 0, sizeof z);
    if (!ds || FAILED(((FxGetDesc_t)VT(ds, 8))(ds, &z))) z.fmt = 0;
    st = DofStencil8(z.fmt);
    g_dofSurfOk = DofBackFmtOk(d->fmt) && st != 0;
    Log("depth of field: the device's surfaces: back buffer %ux%u %s (%lu), multisample %lu; depth-stencil %ux%u %s (%lu), multisample %lu: %s",
        d->w, d->h, DofFmtName(d->fmt), (unsigned long)d->fmt, (unsigned long)d->ms, z.w, z.h, DofFmtName(z.fmt), (unsigned long)z.fmt,
        (unsigned long)z.ms, !DofBackFmtOk(d->fmt) ? "the back buffer's format cannot be copied: off" :
        st == 0 ? "fewer than 8 stencil bits (our codes are their top four): off" : st < 0 ? "a stencil format not known here: tried" : "ok");
    if (!g_dofSurfOk) *fail = DofBackFmtOk(d->fmt) ? "the depth buffer has fewer than 8 stencil bits" : "the back buffer's format cannot be copied";
    return g_dofSurfOk;
}
// v3.44 DF344: *drew = DOFN_DRAWN when the depth of field was drawn, else the reason (each early exit used to be silent)
// v3.72 DH372: the far side's hole quad depth for this room (DofMark / the pause's map): DOF_HOLE_W's depth when the room's
// rule (dof_sim.h DofHolesSharp) makes the pixels with no scene depth sharp and that depth is inside (0, 1); else 0 (none)
static float DofHoleZ(float p22, float p32)
{
    float z;
    if (!DofHolesSharp(g_dofHoleHist, g_dofHoleProbed, g_dofHoles)) return 0.0f;
    z = DofDepthAt(DOF_HOLE_W, p22, p32);
    return z > 0.0f && z < 1.0f ? z : 0.0f;
}
// v3.72.1 DH3721: the walls' view depth for focus F (dof_sim.h DofHoleWallW) when the room's rule is "a closed room"; 0 otherwise
// (DofHoles=2, unprobed, no holes: the holes sharp, as v3.72.0)
static float DofHoleWallNow(float F)
{
    if (DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles) != DOFH_WALL) return 0.0f;
    return DofHoleWallW(g_dofHoleHist, g_dofHoleF, F);
}
// v3.72 DH372: "no-depth pixels N %: sharp (a closed room)" (the probe line and the room line; "" when the room has none)
static void DofHolesText(char *b, int n)
{
    const int why = DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles);
    b[0] = 0;
    if (g_dofHoleProbed && g_dofHoleN && g_dofHoleHist[DOF_PROBE_N])
        sprintf_s(b, (size_t)n, "; no-depth pixels %.0f %%: %s", 100.0 * g_dofHoleHist[DOF_PROBE_N] / g_dofHoleN, kDofHolesWhy[why]);
    if (why == DOFH_WALL && b[0]) {  // v3.72.1 DH3721
        const size_t k = strlen(b);
        sprintf_s(b + k, (size_t)n - k, ", depth %.0f at focus %.0f", DofHoleWallW(g_dofHoleHist, g_dofHoleF, g_dofHoleF), g_dofHoleF);
    }
    else if (!g_dofHoleProbed && g_dofHoles == 1)
        sprintf_s(b, (size_t)n, "; no-depth pixels (if any): %s", kDofHolesWhy[why]);
    else if (g_dofHoles != 1)
        sprintf_s(b, (size_t)n, "; no-depth pixels: %s", kDofHolesWhy[why]);
}
// ---------------------------------------------------------------- v3.72.2 DH3722: the walls' own depth (variant B)
// The QA of v3.72.1 (the Wall Boss room, stage 0x0B room 7): the walls above the drapes stay sharp beside blurred drapes. They
// write no depth: the map renderer draws a model's part list 1 with ZWRITEENABLE 0 (0x42268E in 0x422660; research:
// staging/v3722/RESEARCH_HOLES.md), and v3.72.1 gave every such pixel ONE view depth per room (DofHoleWallW), which cannot
// stand for walls from 300 to 2700 units. Here the room's and the extra model's list 1 are drawn again, depth only, before the
// marking, so each wall pixel gets its own depth. The game's picture is not changed:
// * the capture: 0x422CF0 `call 424830` (room / extra list 1, from 0x422C50 only) -> hkMapList1: the stock call first, then
//   (only when the frame hook asked: DoF draws, DofHoleFill not 0) the list's first part, a copy of the renderer state
//   0xED83D0 (0x470 bytes), the stage-5 skip byte 0xED8840, the viewport and the depth surface, stamped with g_dofHfSeq;
// * the fill (DofHfRun, in the frame hook 0x4EFBCA before DofDrawFrame: the marking and the pause's depth map both see it;
//   never before the room's first probe): our stencil bits mark the pixels with no scene depth (the hole quad at
//   DOF_HOLE_W, ZFUNC GREATER: SH4's depth runs backwards, near 1, far towards 0, a no-depth pixel holds the far end), then
//   the snapshot goes into 0xED83D0, 0x424820 uploads its constants and 0x424830 draws each captured list with ZFUNC
//   GEQUAL, ZWRITE on, colour off, the alpha test at DofHoleFillRef and STENCILFUNC EQUAL that mark (glass or gauze in
//   front of real geometry never gets depth); then the game's memory and every device state the per-part loop touches go
//   back. A fault turns the fill off for the session; v3.72.1's scalar (DofHoleWallW, the hole quad) carries on for every
//   pixel still without depth.
typedef void(__cdecl *DofMapList_t)(void *first);
typedef void(__cdecl *DofMapSetup_t)(void);
typedef HRESULT(STDMETHODCALLTYPE *DofGetIdx_t)(void *, void **, UINT *);
typedef HRESULT(STDMETHODCALLTYPE *DofSetIdx_t)(void *, void *, UINT);
enum { DOFVT_SETIDX = 85, DOFVT_GETIDX = 86 };
#define DOF_HF_STATE 0xED83D0u  // SgEmState (SH4Decomp include/sg_em.h), 0x470 bytes
#define DOF_HF_STATE_N 0x470
#define DOF_HF_GLOB 0xF28DA0u   // the map drawer's statics 0xF28DA0 .. 0xF28F50: its matrices, the matrix cache 0xF28E20, the part's
#define DOF_HF_GLOB_N 0x1B0     // GS registers 0xF28E28, the selected lights 0xF28EE0 (SH4Decomp src/model/sgmap_423210.c)
#define DOF_HF_PRIM 0x5D5280u   // RenderSetGsPrim's primitive type
#define DOF_HF_SKIP 0xED8840u   // 0x422C50's part skip of two stage-5 rooms (set around list 1, 0 after it)
#define DOF_HF_VSC 96           // the vertex shader constants put back (the per-part loop writes c4 .. c7, c11 .. and its lights)
#define DOF_HF_Q1_CAP 24
static __declspec(align(16)) BYTE g_dofHfSnap[2][DOF_HF_STATE_N];
static __declspec(align(16)) BYTE g_dofHfLive[DOF_HF_STATE_N];
static BYTE g_dofHfGlob[DOF_HF_GLOB_N];
typedef struct { void *first, *ds; LONG seq; DWORD room; int parts, skip; Viewport8 vp; } DofHfCap;
static DofHfCap g_dofHfCap[2];              // [0] the room model (0xFD6C50), [1] the extra model (0xFD6C64)
static DWORD g_dofHfQ1Room = 0xFFFFFFFFu;   // Q1: the room whose list 1 was logged, per model (bit 0 room, bit 1 extra)
static int g_dofHfQ1Mask;
static int g_dofHfWhy = DOFHF_OFF, g_dofHfParts;  // this frame's (DofView's line; the re-probe)
static DWORD g_dofViewT;

// Q1 of the research (log level [v], once per room and model): the part counts of the three lists and list 1's parts
static void DofHfQ1(int k, const BYTE *data, const BYTE *first, DWORD room)
{
    int i, n[3];
    const BYTE *p = first;
    for (i = 0; i < 3; ++i) {
        const int o = *(const int *)(data + 8 + 4 * i);
        n[i] = o ? *(const int *)(data + o) : 0;
    }
    LogV("depth of field: stage %lX room %lX: Q1 the %s model %p: lists 0 / 1 / 2: %d / %d / %d part(s)%s", room >> 16, room & 0xFFFF,
         k ? "extra" : "room", (const void *)data, n[0], n[1], n[2], n[1] > DOF_HF_Q1_CAP ? " (list 1: the first 24 below)" : "");
    for (i = 0; p && i < DOF_HF_Q1_CAP && i < n[1]; ++i) {
        const BYTE *regs = p + *(const int *)(p + 4);
        const int box = *(const int *)(p + 0x14), next = *(const int *)p;
        char b[112];
        if (box) {
            const float *f = (const float *)(p + box);
            sprintf_s(b, sizeof b, "box (%.0f %.0f %.0f) - (%.0f %.0f %.0f)", f[0], f[1], f[2], f[4], f[5], f[6]);
        } else {
            strcpy_s(b, sizeof b, "no box (always drawn)");
        }
        LogV("depth of field: Q1 the %s model's list 1 part %d: alpha %08lX prim %08lX cull %u tex %d bank %d mtx %d, %s",
             k ? "extra" : "room", i + 1, *(const DWORD *)(regs + 0x34), *(const DWORD *)(regs + 0x38), (unsigned)p[0x1A],
             (int)*(const short *)(p + 0x0C), (int)*(const short *)(p + 0x0E), (int)*(const short *)(p + 0x18), b);
        p = next ? p + next : NULL;
    }
}
static void DofHfCapture(void *first)
{
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    void *dev = DEV, *ds = NULL;
    const BYTE *data = NULL;
    int k, o = 0;
    for (k = 0; k < 2; ++k) {  // which model: its list 1's first part (the research: data + part_ofs[1] + offset)
        data = *(const BYTE *const *)(ULONG_PTR)(0xFD6C50u + 0x14u * (unsigned)k + 0x0Cu);
        if (!data || *(const DWORD *)data != 0xFC030001u || !(o = *(const int *)(data + 0x0C))) continue;
        if (data + o + *(const int *)(data + o + 4) == (const BYTE *)first) break;
    }
    if (k >= 2) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("depth of field", "00422CF0 drew a list 1 that is neither the room's nor the extra model's: not captured");
        return;
    }
    {
        DofHfCap *c = &g_dofHfCap[k];
        c->first = NULL;  // (not valid while it is written)
        if (!dev || FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &c->vp))) return;
        if (SUCCEEDED(((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &ds)) && ds) ((Release_t)VT(ds, VT_RELEASE))(ds);  // (compared only)
        memcpy(g_dofHfSnap[k], (const void *)(ULONG_PTR)DOF_HF_STATE, DOF_HF_STATE_N);
        c->ds = ds, c->skip = *(volatile BYTE *)DOF_HF_SKIP, c->parts = *(const int *)(data + o), c->room = room;
        c->seq = g_dofHfSeq, c->first = first;
    }
    if (room != g_dofHfQ1Room) g_dofHfQ1Room = room, g_dofHfQ1Mask = 0;
    if (!(g_dofHfQ1Mask & 1 << k)) {
        g_dofHfQ1Mask |= 1 << k;
        DofHfQ1(k, data, (const BYTE *)first, room);
    }
}
static void __cdecl hkMapList1(void *first)  // 422CF0: was `call 424830` (cdecl, one argument; the caller pops it)
{
    ((DofMapList_t)0x424830)(first);  // the stock draw, unchanged (outside our __try: its own faults stay the game's)
    if (!g_dofHfWant) return;
    __try {
        DofHfCapture(first);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_dofHfFault = 1, g_dofHfWant = 0;
        Log("depth of field: the walls' depth capture (00422CF0) faulted: the fill is off for this session (v3.72.1's walls' depth goes on)");
    }
}

// the device states the game's per-part loop changes that FxSave / DofSaveRs do not keep: SHADEMODE and FOGTABLEMODE
// (RenderSetGsPrim), stream 1 (the lit parts' normals), the index buffer, the vertex shader constants
static const DWORD kDofHfRs[] = { 9 /*SHADEMODE*/, 35 /*FOGTABLEMODE*/ };
typedef struct { DWORD rs[2]; void *vb1, *ib; UINT st1, base; float vsc[DOF_HF_VSC][4]; int held; } DofHfDev;
static DofHfDev g_dofHfDev;
static int DofHfDevSave(void *dev, DofHfDev *s)
{
    int i, bad = 0;
    memset(s, 0, sizeof *s);
    for (i = 0; i < 2; ++i)
        if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kDofHfRs[i], &s->rs[i]))) bad = 1;
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 1, &s->vb1, &s->st1))) s->vb1 = NULL, bad = 1;  // AddRef'd
    if (FAILED(((DofGetIdx_t)VT(dev, DOFVT_GETIDX))(dev, &s->ib, &s->base))) s->ib = NULL, bad = 1;      // AddRef'd
    if (FAILED(((FxPsc_t)VT(dev, FXV_GETVSC))(dev, 0, s->vsc, DOF_HF_VSC))) bad = 1;
    if (bad) {
        static int s_logged;
        if (s->vb1) ((Release_t)VT(s->vb1, VT_RELEASE))(s->vb1);
        if (s->ib) ((Release_t)VT(s->ib, VT_RELEASE))(s->ib);
        if (!s_logged++) Log("depth of field: the walls' depth fill: a device query failed (stream 1, indices or vertex shader constants): not filled (logged once)");
        return 0;
    }
    return s->held = 1;
}
static void DofHfDevRestore(void *dev, DofHfDev *s)
{
    int i;
    if (!s->held) return;
    s->held = 0;  // (once, even if a step below faults)
    ((FxPsc_t)VT(dev, FXV_SETVSC))(dev, 0, s->vsc, DOF_HF_VSC);
    ((DofSetIdx_t)VT(dev, DOFVT_SETIDX))(dev, s->ib, s->base);
    ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 1, s->vb1, s->st1);
    for (i = 0; i < 2; ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kDofHfRs[i], s->rs[i]);
    if (s->vb1) ((Release_t)VT(s->vb1, VT_RELEASE))(s->vb1);
    if (s->ib) ((Release_t)VT(s->ib, VT_RELEASE))(s->ib);
}
// the game's memory the redraw changes: the renderer state, the map drawer's statics, the primitive type, the skip byte
static int g_dofHfGameHeld, g_dofHfLivePrim;
static BYTE g_dofHfLiveSkip;
static void DofHfGameSave(void)
{
    memcpy(g_dofHfLive, (const void *)(ULONG_PTR)DOF_HF_STATE, DOF_HF_STATE_N);
    memcpy(g_dofHfGlob, (const void *)(ULONG_PTR)DOF_HF_GLOB, DOF_HF_GLOB_N);
    g_dofHfLivePrim = *(volatile int *)DOF_HF_PRIM, g_dofHfLiveSkip = *(volatile BYTE *)DOF_HF_SKIP;
    g_dofHfGameHeld = 1;
}
static void DofHfGameRestore(void)
{
    if (!g_dofHfGameHeld) return;
    g_dofHfGameHeld = 0;
    memcpy((void *)(ULONG_PTR)DOF_HF_STATE, g_dofHfLive, DOF_HF_STATE_N);
    memcpy((void *)(ULONG_PTR)DOF_HF_GLOB, g_dofHfGlob, DOF_HF_GLOB_N);
    *(volatile int *)DOF_HF_PRIM = g_dofHfLivePrim, *(volatile BYTE *)DOF_HF_SKIP = g_dofHfLiveSkip;
}
// one marking quad at the hole depth z: our bits get `ref` where the stencil test (func, against fref) and the depth test pass
// (zfail: the op where the depth test fails)
static int DofHfMarkQuad(void *dev, float w, float h, float z, DWORD func, DWORD fref, DWORD pass, DWORD zfail)
{
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);  // the far side's test: the stored depth lies behind z
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, func);
    DofRs(dev, 57 /*STENCILREF*/, fref << DOF_STENCIL_SHIFT);
    DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 53 /*STENCILFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 54 /*STENCILZFAIL*/, zfail);
    DofRs(dev, 55 /*STENCILPASS*/, pass);
    return SUCCEEDED(DofQuadZ(dev, w, h, z, 0, -1e9f, 1e9f));
}
// the pass (g_dofCtx saved by the caller: the back buffer and the game's depth-stencil bound). fill = draw the captured lists
// (else DofView 2's masks only). 1 = every draw went through; *faulted = the game's draw faulted.
static int DofHfPass(void *dev, DWORD room, int fill, int *faulted)
{
    FxSurfDesc8 d;
    Viewport8 vp;
    float w, h, z;
    int k, ok, fault = 0;
    const float p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
    *faulted = 0;
    if (!g_dofCtx.rt || !g_dofCtx.ds || FAILED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)) || d.w < 64 || d.h < 64) return 0;
    z = DofDepthAt(DOF_HOLE_W, p22, p32);
    if (!(z > 0.0f && z < 1.0f)) return 0;
    w = (float)d.w, h = (float)d.h;
    vp = g_dofCtx.sv.vp;  // the game's viewport at 0x4EFBCA; the redraw takes each capture's own (the room draw's)
    for (k = 0; k < 2; ++k)
        if (DofHfFresh(g_dofHfCap[k].seq, g_dofHfSeq, g_dofHfCap[k].room, room, g_dofHfCap[k].first)) {
            vp = g_dofHfCap[k].vp;
            break;
        }
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &vp);
    DofStArm(&vp, w, h, -1e9f, 1e9f);  // DF343-001: our bits cleared on every exit below (and by the fault handlers)
    ok = DofStencilClean(dev, w, h, -1e9f, 1e9f) &&  // (the marking starts from zero: DofDrawSides clears them again anyway)
         DofHfMarkQuad(dev, w, h, z, 8 /*ALWAYS*/, DOF_HF_M1, 3 /*REPLACE*/, 1 /*KEEP*/);  // M1 = no scene depth
    if (ok && fill && DofHfDevSave(dev, &g_dofHfDev)) {
        FxBase(dev);  // (stage 1 off, no wrap, cull none; the game's loop sets stage 0, cull, blend, fog, shade per part)
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);  // the map path sets no pixel shader: the fixed stages give the texel's alpha
        DofRs(dev, 7 /*ZENABLE*/, 1);
        DofRs(dev, 23 /*ZFUNC*/, 7 /*GREATEREQUAL*/);  // reversed depth: nearer = greater (the game's own list-0 test)
        DofRs(dev, 14 /*ZWRITEENABLE*/, 1);
        DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
        DofRs(dev, 15 /*ALPHATESTENABLE*/, 1);
        DofRs(dev, 25 /*ALPHAFUNC*/, 7 /*GREATEREQUAL*/);
        DofRs(dev, 24 /*ALPHAREF*/, (DWORD)g_dofHoleFillRef);
        DofRs(dev, 52 /*STENCILENABLE*/, 1);
        DofRs(dev, 56 /*STENCILFUNC*/, 3 /*EQUAL*/);
        DofRs(dev, 57 /*STENCILREF*/, DOF_HF_M1 << DOF_STENCIL_SHIFT);
        DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
        DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);  // (the nearest layer wins by depth, not the first drawn)
        DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
        DofHfGameSave();
        __try {
            for (k = 0; k < 2; ++k) {
                const DofHfCap *c = &g_dofHfCap[k];
                if (!DofHfFresh(c->seq, g_dofHfSeq, c->room, room, c->first)) continue;
                if (c->ds != g_dofCtx.ds) {  // (the room drawn into another depth surface: not ours to fill; pointer identity
                    static volatile LONG s_q;  // as FxOnBackBuffer's)
                    if (LogQuota(&s_q, 3))
                        LogAnomaly("depth of field", "the walls' depth fill: the %s model's list 1 was drawn with depth surface %p, "
                                   "the frame hook has %p: not filled", k ? "extra" : "room", c->ds, g_dofCtx.ds);
                    continue;
                }
                memcpy((void *)(ULONG_PTR)DOF_HF_STATE, g_dofHfSnap[k], DOF_HF_STATE_N);
                *(volatile BYTE *)DOF_HF_SKIP = (BYTE)c->skip;
                ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)&c->vp);  // (Viewport_t takes a non-const pointer)
                ((DofMapSetup_t)0x424820)();      // the list's constants from the snapshot, the matrix cache reset
                ((DofMapList_t)0x424830)(c->first);  // the game's own loop: textures, buffers, shaders, cull, its frustum cull
                g_dofHfParts += c->parts;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            fault = 1;
        }
        DofHfGameRestore();
        DofHfDevRestore(dev, &g_dofHfDev);
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &vp);
    }
    if (ok && g_dofView == 2) {  // DofView 2: M1 pixels the fill wrote depth to become M2 (their depth now fails the hole test)
        ok = DofHfMarkQuad(dev, w, h, z, 3 /*EQUAL*/, DOF_HF_M1, 1 /*KEEP*/, 6 /*INVERT*/);
        if (ok) {
            DofFlatStates(dev);
            DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);
            DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
            DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
            DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
            DofRs(dev, 52 /*STENCILENABLE*/, 1);
            DofRs(dev, 56 /*STENCILFUNC*/, 3 /*EQUAL*/);
            DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
            DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);
            DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
            DofRs(dev, 57 /*STENCILREF*/, DOF_HF_M1 << DOF_STENCIL_SHIFT);
            ok = SUCCEEDED(DofQuadZ(dev, w, h, 0.0f, DOF_VIEW_HOLE, -1e9f, 1e9f));
            DofRs(dev, 57 /*STENCILREF*/, DOF_HF_M2 << DOF_STENCIL_SHIFT);
            ok = ok && SUCCEEDED(DofQuadZ(dev, w, h, 0.0f, DOF_VIEW_FILLED, -1e9f, 1e9f));
            DofRs(dev, 27 /*ALPHABLENDENABLE*/, 0);
        }
    }
    if (!DofStDisarm(dev)) ok = 0;  // our bits back to zero (the marking expects them so)
    *faulted = fault;
    return ok;
}
// the frame hook's step, before DofDrawFrame (draw / cap: depth of field draws / the pause's copy is taken this frame)
// v3.81 F1: fog = the fog's slices draw this frame: FogFrame calls this BEFORE them (draw 0, cap 0, fog 1) and stamps
// g_dofHfDoneFrame; never nested in another g_dofCtx save (FogDraw saves its own after this returned)
static void DofHfRun(void *dev, DWORD room, int draw, int cap, int fog)
{
    const int holesWhy = DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles);
    int k, fresh = 0, fill, ok = 1, faulted = 0, rescued = 0;
    // v3.77 DU377: an unprobed room may be filled only while the session's read back is not trusted (no probe will come) and the
    // room is a known closed room (dof_sim.h DofHfUnprobedOk); a working read back gives 0 here: v3.76's rule exactly
    const int unprobedOk = !g_dofHoleProbed &&
                           DofHfUnprobedOk(g_dofHfUnprobed, g_dofProbeOn && (RbOff() || g_dofRbBad || RbUnreliable()), (unsigned long)room);
    for (k = 0; k < 2; ++k) fresh |= DofHfFresh(g_dofHfCap[k].seq, g_dofHfSeq, g_dofHfCap[k].room, room, g_dofHfCap[k].first);
    g_dofHfWhy = DofHoleFillWhy(g_dofHoleFill, g_dofHfSite, g_dofHfFault, g_dofHoleProbed, holesWhy, g_dofHoleHist[DOF_PROBE_N],
                                DofHfWillDraw(draw, cap, fog), fresh, unprobedOk);
    g_dofHfUnprobedNow = unprobedOk && g_dofHfWhy == DOFHF_FILL;
    g_dofHfParts = 0, g_dofViewHoleW = 0.0f, g_dofViewHoleCode = -1;
    fill = g_dofHfWhy == DOFHF_FILL;
    if (!fill && !(g_dofView == 2 && draw)) return;
    if (!DofCtxSave(dev, &g_dofCtx, 0)) return;  // (a failed query: skipped; FxSave logged it once)
    __try {
        ok = DofHfPass(dev, room, fill, &faulted);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faulted = 1;
        __try {
            DofHfGameRestore();
            DofHfDevRestore(dev, &g_dofHfDev);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        DofCtxRescue(dev, &g_dofCtx);  // (the stencil cleanup, the states, the target)
        rescued = 1;
    }
    if (!rescued) DofCtxRestore(dev);
    if (faulted) {
        g_dofHfFault = 1, g_dofHfWant = 0, g_dofHfParts = 0;
        Log("depth of field: stage %lX room %lX: the walls' depth fill faulted: off for this session (v3.72.1's walls' depth goes on)",
            room >> 16, room & 0xFFFF);
    } else if (!ok) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("depth of field", "the walls' depth fill: a draw failed (this frame without it)");
    } else if (fill && g_dofHfParts && !g_dofHfFilled++) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 200))
            Log("depth of field: stage %lX room %lX: the walls' depth fill draws (%s, list 1: %d part(s), alpha ref %d)", room >> 16,
                 room & 0xFFFF, g_dofHfUnprobedNow ? "unprobed: a known closed room, the read back is not trusted; "  // v3.77 DU377
                 "[ScreenEffects] DofHoleFillUnprobed=0 = v3.76" : g_dofHoleFill >= 2 ? "DofHoleFill=2" : "a closed room", g_dofHfParts,
                 g_dofHoleFillRef);
    }
}
// after a room's first filled frame: one more probe (the first one's cost), only for the log line; the room's rule keeps the
// first probe (its histogram is put back)
static void DofHfReprobe(void *dev, DWORD room, float F, const float fig[2][2], int figOk, const Viewport8 *vp)
{
    unsigned hist[DOF_PROBE_N + 1], n = g_dofHoleN, nNew;
    const int probed = g_dofHoleProbed;
    const float f0 = g_dofHoleF;
    FxSurfDesc8 d;
    double before, after = -1.0;
    g_dofHfReprobe = 1;
    memcpy(hist, g_dofHoleHist, sizeof hist);
    before = n ? 100.0 * hist[DOF_PROBE_N] / n : 0.0;
    g_dofHoleProbed = 0;
    if (DofCtxSave(dev, &g_dofCtx, 0)) {
        const float p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
        if (g_dofCtx.rt && g_dofCtx.ds && SUCCEEDED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)))
            DofProbeRun(dev, g_dofCtx.ds, (int)d.w, (int)d.h, p22, p32, F, fig, figOk, vp);
        DofCtxRestore(dev);
    }
    nNew = g_dofHoleN;
    if (g_dofHoleProbed && nNew) after = 100.0 * g_dofHoleHist[DOF_PROBE_N] / nNew;
    memcpy(g_dofHoleHist, hist, sizeof hist), g_dofHoleN = n, g_dofHoleProbed = probed, g_dofHoleF = f0;  // the first probe's
    if (after >= 0.0)
        Log("depth of field: stage %lX room %lX: no-depth pixels %.0f %% -> %.0f %% with the walls' own depth (list 1: %d part(s); "
            "the room's rule keeps the first probe)", room >> 16, room & 0xFFFF, before, after, g_dofHfParts);
    else
        Log("depth of field: stage %lX room %lX: the re-probe with the walls' own depth read nothing (no-depth pixels %.0f %% before it; "
            "not tried again in this room)", room >> 16, room & 0xFFFF, before);
}
// hidden [ScreenEffects] DofHoleFill / DofHoleFillRef / DofView: at the start and at every Options exit (SetResIndex)
static void DofHfReadIni(int start)
{
    const int f = DofHoleFillMode(GetPrivateProfileIntA("ScreenEffects", "DofHoleFill", DOF_HF_DEF, g_iniPath));
    const int r = DofHoleFillRef(GetPrivateProfileIntA("ScreenEffects", "DofHoleFillRef", DOF_HF_REF_DEF, g_iniPath));
    const int v = DofViewMode(GetPrivateProfileIntA("ScreenEffects", "DofView", 0, g_iniPath));
    if (!start && f == g_dofHoleFill && r == g_dofHoleFillRef && v == g_dofView) return;
    g_dofHoleFill = f, g_dofHoleFillRef = r, g_dofView = v;
    if (!start || f != DOF_HF_DEF || r != DOF_HF_REF_DEF || v)
        Log("depth of field: [ScreenEffects] DofHoleFill=%d (%s), DofHoleFillRef=%d, DofView=%d (%s)%s", f,
            f == 0 ? "off: v3.72.1's walls' depth" : f == 1 ? "Auto: closed rooms" : "every probed room with holes", r, v,
            v == 1 ? "the stencil codes as colours" : v == 2 ? "the no-depth masks; the blur is not drawn" : "off",
            start ? "" : " (read again at the Options exit)");
}
// v3.77 DU377: hidden [ScreenEffects] DofHoleFillUnprobed (0 / 1, default 1): at the start and at every Options exit; a line
// only when it is off or changed (the default writes nothing: the log of a working backend stays as v3.76's)
static void DofHfUnprobedReadIni(int start)
{
    const int u = GetPrivateProfileIntA("ScreenEffects", "DofHoleFillUnprobed", DOF_HF_UNPROBED_DEF, g_iniPath) != 0;
    if (!start && u == g_dofHfUnprobed) return;
    g_dofHfUnprobed = u;
    if (!start || u != DOF_HF_UNPROBED_DEF)
        Log("depth of field: [ScreenEffects] DofHoleFillUnprobed=%d (%s)%s", u,
            u ? "with the read back not trusted, the walls' depth fill runs without a probe in a known closed room" :
            "off: no walls' depth fill without a probe (v3.76)", start ? "" : " (read again at the Options exit)");
}
// v3.74 FR374: hidden [ScreenEffects] DofRadius (0 / 1; v3.74.0 release: default 1, the user's choice 2026-12-06), DofRadiusInner, DofRadiusOuter (0 = the Normal preset's); one line at
// the start, read again at every Options exit (a changed value: one more line; the weight snaps)
static void DofRadReadIni(int start)
{
    const int on = GetPrivateProfileIntA("ScreenEffects", "DofRadius", 1, g_iniPath) != 0;
    const int ki = GetPrivateProfileIntA("ScreenEffects", "DofRadiusInner", 0, g_iniPath);
    const int ko = GetPrivateProfileIntA("ScreenEffects", "DofRadiusOuter", 0, g_iniPath);
    if (!start && on == g_dofRad && ki == g_dofRadInKey && ko == g_dofRadOutKey) return;
    g_dofRadInKey = ki, g_dofRadOutKey = ko;
    DofRadPick(ki, ko, &g_dofRadIn, &g_dofRadOut);
    g_dofRadT = 0.0f, g_dofRadSnap = 1, g_dofCtrOk = 0;
    g_dofRad = on;
    Log("depth of field: [ScreenEffects] DofRadius=%d, DofRadiusInner=%d, DofRadiusOuter=%d: %s (sharp within %.0f of her centre, the "
        "deepest blur from %.0f%s; with the focus beyond %.0f, faded in from %.0f; not with the Shoulder camera)%s", on, ki, ko,
        on ? "the focus radius round the player (v3.74.0: on by default, a hidden key)" : "off: the depth rule alone (v3.73)", g_dofRadIn, g_dofRadOut,
        ki <= 0 && ko <= 0 ? ": the Normal preset" : "", DOF_RAD_F1, DOF_RAD_F0, start ? "" : " (read again at the Options exit)");
}
static void DofViewReread(void) { if (g_dofOn) DofHfReadIni(0), DofHfUnprobedReadIni(0), DofRadReadIni(0); }  // v3.77 DU377: + DofHoleFillUnprobed
// DofView's line, at most once a second while it is on
static void DofViewLog(DWORD room, float F, int farOnly)
{
    const DWORD t = GetTickCount();
    char code[24];
    if (!g_dofView || t - g_dofViewT < 1000u) return;
    g_dofViewT = t;
    if (g_dofViewHoleCode >= 0) sprintf_s(code, sizeof code, "%d", g_dofViewHoleCode);
    else strcpy_s(code, sizeof code, g_dofView == 2 ? "not marked" : "none");
    Log("depth of field: DofView %d: stage %lX room %lX: focus %.0f, %s; holeW %.0f, hole code %s; fill %s; list 1: %d part(s) drawn",
        g_dofView, room >> 16, room & 0xFFFF, F, farOnly ? "the far side only" : "both sides", g_dofViewHoleW, code,
        kDofHfWhy[g_dofHfWhy], g_dofHfParts);
}
// the site (DofInstall, after the frame hook is in): byte-checked, refused on a mismatch (v3.72.1's behaviour)
static void DofHfInstall(void)
{
    static const Site kList1 = { 0x422CF0, { 0xE8, 0x3B, 0x1B, 0x00, 0x00, 0x83, 0xC4, 0x04 }, 8 };  // call 424830; add esp,4
    static const Site kSetup = { 0x424820, { 0xE8, 0x6B, 0xF8, 0xFF, 0xFF, 0xC7, 0x05, 0x20, 0x8E, 0xF2, 0x00 }, 11 };  // call 424090; mov [F28E20],
    static const Site kDraw = { 0x424830, { 0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x5D, 0x08, 0x56 }, 8 };  // push ebp; mov ebp,esp; push ebx; mov ebx,[ebp+8]
    if (!g_dofHoleFill) {
        Log("depth of field: [ScreenEffects] DofHoleFill=0: the walls' depth fill is off (v3.72.1; 00422CF0 not patched; a restart "
            "is needed to turn it on)");
        return;
    }
    if (!SiteOk(&kList1) || !SiteOk(&kSetup) || !SiteOk(&kDraw)) {
        Log("depth of field: %s is not stock (another mod?): no walls' depth fill (v3.72.1's walls' depth)", !SiteOk(&kList1) ?
            "the room list 1 call 00422CF0" : !SiteOk(&kSetup) ? "the list setup 00424820" : "the list draw 00424830");
        return;
    }
    if (!PokeBranch(0x422CF0, 0xE8, (const void *)hkMapList1, 5)) {
        Log("depth of field: 00422CF0 could not be written: no walls' depth fill (v3.72.1's walls' depth)");
        return;
    }
    g_dofHfSite = 1;
    Log("depth of field: the walls' depth fill: 00422CF0 hooked (the room and extra models' list 1, drawn without depth, captured "
        "and drawn again depth-only before the marking); DofHoleFill=%d, alpha ref %d", g_dofHoleFill, g_dofHoleFillRef);
}

// v3.52 FX352: farOnly = the player is close to the camera (DOFF_CLOSE): the plan's near side is dropped (DofPlanFarOnly)
static int DofDrawFrame(void *dev, int draw, int cap, float F, int strength, int farOnly, int *nSlices, int *nDraws, const char **fail,
                        int *drew)
{
    FxSurfDesc8 d;
    DofPlanT pl;
    DofSliceList all;  // v3.47 DF347: the pause's depth map (the band grid), was High's plan
    float p22, p32, w, h, holeZ, holeW;
    int ok = 1;
    *fail = NULL;
    *drew = DOFN_NOPLAN;
    __try {
        p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        p22 = p32 = 0.0f;
    }
    holeZ = DofHoleZ(p22, p32);  // v3.72 DH372: the room's rule (0: the holes stay blurred, or the depth is out of range)
    holeW = holeZ > 0.0f ? DofHoleWallNow(F) : 0.0f;  // v3.72.1 DH3721: the walls' depth for this focus (0: sharp)
    // (no plan: `draw` is this function's copy; the caller's stays 1 and tallies *drew = DOFN_NOPLAN, set above, on both the
    // early return below and the capture path: DofFrame's DofNote(draw ? drew : why). Codex inspection 4, DF344-TALLY-1)
    if (draw && !DofMakePlan(F, p22, p32, strength, &pl)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5)) LogAnomaly("depth of field", "no slices for focus %.0f (projection z column %g %g): not drawn", F, p22, p32);
        draw = 0;
    } else if (draw && farOnly && !DofPlanFarOnly(&pl, strength)) {  // v3.52 FX352: nothing beyond her within the far plane
        draw = 0;  // (*drew stays DOFN_NOPLAN: "no slice between the near and far planes"; not an anomaly)
    } else if (draw && !cap && g_dofGpuNow >= BGG_HALF && !DofPlanHalf(&pl, strength)) {  // v3.70.1 DF3701: the GPU ladder, level 1+
        draw = 0;  // (never: a side keeps its last slice)
    }
    if (!draw && !cap) return 1;
    if (!DofShader(dev)) return *fail = "the 4-tap shader could not be made", 0;
    if (!DofCtxSave(dev, &g_dofCtx, 3)) {  // DF343-001b (a failed query: skipped; restored on every exit from here); v3.47 DF347: c0..c2
        if (draw) *drew = DOFN_NOSTATE;
        return 1;
    }
    if (g_dofCtx.rt && !g_dofCtx.ds) {  // no depth-stencil bound in this frame: nothing to slice; skipped (not a failure)
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5)) LogAnomaly("depth of field", "no depth-stencil surface at 004EFBCA (frame %ld): skipped", g_fxFrame);
        DofCtxRestore(dev);
        if (draw) *drew = DOFN_NODS;
        return 1;
    }
    if (!g_dofCtx.rsSaved || !g_dofCtx.rt || !g_dofCtx.ds || FAILED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)) ||
        d.w < 64 || d.h < 64 || !DofSurfaces(dev, &d, g_dofCtx.ds, fail)) {  // v3.61 DF361: the formats (was 32-bit only), logged once
        if (!*fail)
            *fail = !g_dofCtx.rsSaved ? "a stencil state could not be read" : !g_dofCtx.rt ? "no render target" :
                    !g_dofCtx.ds ? "no depth-stencil surface" : "the back buffer is smaller than 64 x 64 or its description failed";
        DofCtxRestore(dev);
        return 0;
    }
    w = (float)d.w, h = (float)d.h;
    if (!DofChainReady(dev, (int)d.w, (int)d.h, d.fmt)) {
        DofCtxRestore(dev);
        if (draw) *drew = DOFN_NORT;
        if (++g_dofRtFails < 3) return 1;  // a full video memory for a moment: not drawn this frame, tried again
        return *fail = "our render targets could not be made three times in a row", 0;
    }
    g_dofRtFails = 0;
    if (FAILED(((FxCopyRects_t)VT(dev, DOFVT_COPYRECTS))(dev, g_dofCtx.rt, NULL, 0, g_dofFull.surf, NULL))) {
        DofCtxRestore(dev);
        return *fail = "the scene could not be copied (CopyRects)", 0;
    }
    if (!cap) g_dofCapOk = 0;  // the scene copy and its levels now hold this frame, not the pause's
    ok = DofRunChain(dev, g_dofCtx.ds);
    if (ok && cap) {  // the paused scene for the page: the copy (clean) and its depth map at this focus
        g_dofCapOk = 1, g_dofCapFrame = g_fxFrame, g_dofCapF = F, g_dofBandOk = g_dofBandCard = 0;
        g_dofCapClose = farOnly;  // v3.52 FX352: the page's preview of this pause drops the near side too
        if (F > 0.0f && DofMakeBandList(F, p22, p32, &all) && DofRtMake(dev, &g_dofBand, (int)d.w, (int)d.h, 21, "the depth map") &&
            DofBandDraw(dev, all.s, all.n, DOF_BAND_UNIT, g_dofCtx.ds, w, h, holeZ, DofBandHoleAlpha(F, holeW)))  // v3.47 DF347: the band grid's index x 8 (v3.72 DH372: + the holes at the focus's index)
            g_dofBandOk = 1, g_dofBandW = (int)d.w, g_dofBandH = (int)d.h;
        LogV("depth of field: the paused scene kept for the Screen Effects preview: %dx%d copy + blur levels%s (focus %.0f%s, frame %ld)", (int)d.w,
             (int)d.h, g_dofBandOk ? " + its depth map" : " (no depth map: the page shows preview.dds with a sample depth)", F,
             farOnly ? ", the player close to the camera: the far side only" : "", g_dofCapFrame);  // v3.52 FX352
    }
    if (!DofTargetBack(dev, g_dofCtx.rt, g_dofCtx.ds, &g_dofCtx.sv.vp)) ok = 0;
    if (ok && draw) {
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_dofCtx.sv.vp);
        static DofFeatherT s_ft;  // v3.71 DF371: the depth feather of this plan (game thread only; ~1 KB, kept off the stack)
        *nSlices = pl.n;
        DofFeatherPlan(&pl, F, p22, p32, DofFeatherLadder(g_dofFeather, g_dofGpuNow >= BGG_HALF), &s_ft);  // (the ladder's half steps: 2)
        // v3.74 FR374: the radius frame when DofFrame gave a weight (DofRadius=1, a far camera) and the spheres project; else v3.73's
        int radOn = 0;
        static DofRadT s_rad;
        if (g_dofRadNow > 0.0f && !farOnly && DofRadPlan(g_dofRadNow, strength, g_dofRadIn, g_dofRadOut, &s_rad)) {
            radOn = DofRadPrep(&g_dofCtx.sv.vp, p22, p32, s_rad.r[0]);
            if (!radOn) {
                static volatile LONG s_q;
                if (LogQuota(&s_q, 5))
                    LogV("depth of field: the focus radius's spheres could not be projected (her centre at view depth %.0f, the outer radius "
                         "%.0f, or no centre this frame): the depth rule alone this frame", g_dofRadHc[3], s_rad.r[0]);
            }
        }
        g_dofRadSph = radOn ? s_rad.n : -1;
        DofStArm(&g_dofCtx.sv.vp, w, h, -1e9f, 1e9f);  // DF343-001: cleaned below on every exit, failures included
        g_dofViewHoleW = holeW, g_dofViewHoleCode = holeZ > 0.0f ? DofHoleCode(&pl.side[DOF_FAR], holeW) : -1;  // v3.72.2 DH3722: DofView's line
        ok = DofDrawSides(dev, &pl, strength, 0, w, h, nDraws, &s_ft, holeZ, holeW, radOn ? &s_rad : NULL);  // v3.47 DF347: far, then near (v3.72 DH372: + the holes)
        if (!DofStDisarm(dev)) ok = 0;
        if (ok) *drew = DOFN_DRAWN;
    }
    DofCtxRestore(dev);
    if (!ok) return *fail = "a draw failed", 0;
    return 1;
}
// v3.59 DF359: Spirit Vision draws its edge world in this frame's scene pass 0x4EFBFD (or, failing that, at 0x55AC29):
// screenfx.inc's own test (GvNoiseOff's, without its log). Read here, before the light grid, in the same frame.
static int DofSpiritNow(void)
{
    return g_fxOn && g_spInstalled && g_fx[FX_FILTER] == FXF_GHOST && GvEdgesOk() && (FxSceneGate() || FxCaptureGate());
}
// the room's depth probe, once (v3.80 E4: moved here from DofFrame unchanged, so the fog can run it with depth of field Off;
// who = the log's owner). The probe's verdict is shared: g_dofProbeState 1 on, 2 off in this room (DofRoomTick resets it).
static void DofProbeStep(void *dev, DWORD room, float F, float fig[2][2], int figOk, const Viewport8 *vp, const char *who)
{
    FxSurfDesc8 d;
    int v = DOFP_NONE;
    float p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
    if (DofCtxSave(dev, &g_dofCtx, 0)) {  // DF343-001b: restored here, or by DofFrameC's handler on a fault
        if (g_dofCtx.rt && g_dofCtx.ds && SUCCEEDED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)))
            v = DofProbeRun(dev, g_dofCtx.ds, (int)d.w, (int)d.h, p22, p32, F, (const float(*)[2])fig, figOk, (Viewport8 *)vp);
        DofCtxRestore(dev);
    }
    if (DofProbeRetry(v, RbOff(), ++g_dofProbeTries)) {  // v3.45 RB345-01: nothing read this time: pending
        g_dofProbeNext = g_dofEligible + DOF_PROBE_AFTER;
        LogT("%s: the room's depth probe read nothing (try %d of %d; the read back is not given up): "
             "tried again in %d frames", who, g_dofProbeTries, DOF_PROBE_TRIES, DOF_PROBE_AFTER);
    } else {
        g_dofProbeVerdict = v;
        g_dofProbeState = v == DOFP_FLAT || v == DOFP_PLAYER ? 2 : 1;
        if (g_dofProbeState == 2) {  // v3.61 DF361: a room turned off is always written (was verbose only; bounded)
            static volatile LONG s_q;
            if (LogQuota(&s_q, 30))
                Log("%s: stage %lX room %lX: off in this room: the depth probe found %s (its line above has the codes; "
                    "[ScreenEffects] DofProbe=0 draws every room unprobed)", who, room >> 16, room & 0xFFFF, kDofProbeName[v]);
        }
    }
}
static void DofFrame(void *dev)
{
    const int phase = *(volatile int *)0xFD5C20, capture = *(volatile int *)0x12E3E2C == 1, play = FxGameplay();
    const int rowPlay = DofPlayGet(), rowCut = DofCutGet(), strength = DofPhaseStr(rowPlay, rowCut, phase);  // v3.71 DF371: the phase's row (was mode, strength)
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    int dfOk, gate, cap, draw = 0, src = DOFF_NONE, figOk = 0, nSlices = 0, nDraws = 0, why = DOFN_DRAWN, drew = DOFN_NOPLAN;
    float F = 0.0f, pw = 0.0f, fig[2][2], dt;
    Viewport8 vp;
    LARGE_INTEGER t0, t1;
    const char *fail = NULL;
    if (!g_dofQf.QuadPart) QueryPerformanceFrequency(&g_dofQf);
    QueryPerformanceCounter(&t0);
    dt = g_dofLastT && g_dofQf.QuadPart ? (float)((double)(t0.QuadPart - g_dofLastT) / (double)g_dofQf.QuadPart) : 0.0f;
    g_dofLastT = t0.QuadPart;
    if (capture && play) g_dofCapSeen = g_fxFrame;  // the pause picture's frame: our copies are this pause's only if taken in it
    gate = DofGateRows(rowPlay, rowCut, play, phase, *(volatile int *)0xFD6C78 != 0, DofIsRoom302(room >> 16));  // v3.71 DF371: the two rows
    gate = DofGateSpirit(gate, gate == DOFG_ON && DofSpiritNow(), g_dofSpiritKeep);  // v3.59 DF359: Spirit Vision stays sharp
    if (gate == DOFG_SPIRIT && !g_dofSpiritSeen) {  // v3.59 DF359: once a session (the room line counts the frames)
        g_dofSpiritSeen = 1;
        Log("depth of field: Spirit Vision draws: depth of field keeps out of it (its edge world, ghosts, auras and soul fires stay "
            "sharp; the room line counts these frames as \"%s\"; [ScreenEffects] DofSpirit=1 blurs first, as v3.58)", kDofWhyNot[DOFN_SPIRIT]);
    }
    cap =capture && play && (phase == 0 || phase == 1) && g_dofRows && DofPreviewable() && g_dofCapFrame != g_fxFrame;
    // v3.72.2 DH3722: the next room draw keeps its list 1 for the fill only while depth of field is asked for (one frame late)
    // v3.81 F1: + the fog's gate (its slices need the walls' depth too, with depth of field Off)
    g_dofHfWant = DofHfWantCap(g_dofHfSite, g_dofHoleFill, g_dofHfFault, g_dofFailed, gate == DOFG_ON, cap, g_fogWantsFill);
    if (play) DofRoomTick(room);
    if (gate == DOFG_OFF && !cap) {  // Off: our targets go when the address space runs low (else kept for the next use)
        if ((g_dofFull.tex || g_dofBand.tex) && !FxPageShown() && phase != 2 && DofVaMarginMb() < DOF_KEEP_MARGIN_MB) {
            char whyFree[96];
            sprintf_s(whyFree, sizeof whyFree, "Off and the address space has %d MB left", DofVaMarginMb());
            DofFreeAll(whyFree);
        }
        return;
    }
    if (gate != DOFG_ON && play && DofGateWhyNot(gate) > 0) DofNote(DofGateWhyNot(gate));  // v3.44 DF344: by design, counted
    if (gate != DOFG_ON && !cap) return;
    if (g_dofFailed || !FxOnBackBuffer(dev)) {
        if (gate == DOFG_ON) ++g_dofEligible, DofNote(g_dofFailed ? DOFN_FAILED : DOFN_NOTBACK);  // v3.44 DF344 (was silent)
        return;
    }
    DofDevCheck(dev);
    if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &vp))) {
        if (gate == DOFG_ON) ++g_dofEligible, DofNote(DOFN_NOVP);
        return;
    }
    {
        const int sceneOn = *(volatile int *)0x137FA1C != 0 && *(volatile int *)0x137FA10 != 0;
        const float sceneF = *(volatile float *)0x137FA04;  // 0x566A10's centre (DofState.dist[2] at 0x137F9E8 + 0x1C)
        const int playerOk = DofPlayer(&vp, &pw, fig, &figOk);
        float Ft = 0.0f;
        src = DofPickFocus(phase, sceneOn, sceneF, playerOk && (figOk || phase == 0), pw, &Ft);
        if (src != DOFF_NONE) {
            g_dofF = DofFocusStep(g_dofF, Ft, dt, !DofSameSubject(src, g_dofFocusSrc));  // v3.52 FX352: player <-> close: no snap
            F = g_dofF;
        } else {
            why = DofNoFocusWhy(playerOk, pw, figOk, phase);
        }
        if (!DofSameSubject(src, g_dofFocusSrc)) {  // v3.52 FX352: (was src != g_dofFocusSrc)
            static volatile LONG s_q;
            if (LogQuota(&s_q, 200))
                LogV("depth of field: stage %lX room %lX: focus %s (%.0f)%s%s (the player's view depth %.0f)", room >> 16, room & 0xFFFF,
                     kDofFocusName[src], Ft, src == DOFF_NONE ? ": " : "", src == DOFF_NONE ? kDofWhyNot[why] : "", pw);
        }
        if (src == DOFF_CLOSE && !g_dofCloseSeen) {  // v3.52 FX352: the first close shot of a room
            static volatile LONG s_q;
            g_dofCloseSeen = 1;
            if (LogQuota(&s_q, 300))
                LogV("depth of field: stage %lX room %lX: the player is close to the camera (view depth %.0f): the focus on the player "
                     "(%.0f), the far side only (v3.51 took this for a first-person view and drew nothing)", room >> 16, room & 0xFFFF, pw, F);
        }
        g_dofFocusSrc = src;
    }
    {   // v3.61 DF361: a Room 302 cut-scene through the player's eyes is its first-person view: by design, not a refusal
        const int g2 = DofGateFpCut(gate, src, DofIsRoom302(room >> 16), phase, pw);
        if (g2 != gate) gate = g2, DofNote(DOFN_FP);
    }
    if (gate == DOFG_ON) {
        ++g_dofEligible;
        if (src != DOFF_NONE && g_dofProbeState == 0 && GtFadeLiveNow()) ++g_dofProbeFadeSkip;
        if (src != DOFF_NONE && g_dofProbeState == 0 && !GtFadeLiveNow()) {  // v3.69 DF369: not in a frame with her fade (her figure may be gone); the room's probe, after its load settled; nothing drawn until it answered
            if (g_dofEligible >= g_dofProbeNext && !capture)  // v3.45 RB345-01: a retry waits DOF_PROBE_AFTER more
                DofProbeStep(dev, room, F, fig, figOk, &vp, "depth of field");  // v3.80 E4: the block moved into a helper (FogFrame runs it too)
        }
        if (src != DOFF_NONE) why = g_dofProbeState == 0 ? DOFN_PROBEWAIT : g_dofProbeState == 2 ? DOFN_PROBEOFF : DOFN_DRAWN;
        draw = src != DOFF_NONE && g_dofProbeState == 1;
    }
    if (g_dofRad) {  // v3.74 FR374: the radius rule's weight: far cameras only (the player the focus, in play, not the Shoulder camera)
        const float tgt = src == DOFF_PLAYER && phase == 0 && g_dofCtrOk && !CamOtsDriving() ? DofRadWeight(F) : 0.0f;
        g_dofRadT = DofRadEase(g_dofRadT, tgt, dt, g_dofRadSnap);
        g_dofRadSnap = 0;
    }
    g_dofGpuNow = cap ? 0 : BgGpuLevel();  // v3.69 DF369 (R4 F2): the GPU ladder
    if (draw && !cap) g_bgGpuDofStamp = g_bgFrameNo;  // (it would draw: the ladder's level 1 .. 3 are useful)
    if (draw && !cap && g_dofGpuNow >= BGG_OFF) draw = 0, why = DOFN_SHED;
    if (!draw && !cap) {
        if (gate == DOFG_ON) DofNote(why);
        return;
    }
    // v3.72.2 DH3722: the walls' own depth first, so the marking and the pause's depth map both see it; after the room's first
    // filled frame one more probe for the log; DofView 2 shows its masks on the unblurred picture (a test aid: not tallied)
    // v3.81 F1: the fog ran it already this frame (before its slices): not twice (DofView 2's masks still drawn)
    if (g_dofHfDoneFrame != g_fxFrame || g_dofView == 2) DofHfRun(dev, room, draw, cap, 0);
    // (the re-probe only with verbose logging on: the first live run measured it at 52 ms on a room's first entry, 12 ms after)
    // (v3.77 DU377: + the room probed: an unprobed fill has no read back to re-probe with; a probed room is the only one that filled before)
    if (g_logLevel >= 2 && g_dofHfWhy == DOFHF_FILL && g_dofHfParts && !g_dofHfFault && !g_dofHfReprobe && !capture && draw && g_dofHoleProbed)
        DofHfReprobe(dev, room, F, (const float(*)[2])fig, figOk, &vp);
    if (g_dofView == 2 && !cap) {
        g_dofGpuNow = 0;
        DofViewLog(room, F, src == DOFF_CLOSE);
        return;
    }
    g_dofRadNow = g_dofRad ? g_dofRadT : 0.0f;  // v3.74 FR374 (DofDrawFrame's live draw only; 0: v3.73's path)
    g_dofRadSph = -1;
    dfOk = DofDrawFrame(dev, draw, cap, F, strength, src == DOFF_CLOSE || g_dofGpuNow >= BGG_FAR, &nSlices, &nDraws, &fail, &drew);
    g_dofRadNow = 0.0f;
    DofViewLog(room, F, src == DOFF_CLOSE || g_dofGpuNow >= BGG_FAR);  // v3.72.2 DH3722 (DofView on: once a second)
    g_dofGpuNow = 0;
    if (!dfOk) {  // v3.52 FX352: + farOnly
        if (gate == DOFG_ON) DofNote(DOFN_FAILED);
        DofFail(fail ? fail : "a draw failed", E_FAIL);
        return;
    }
    QueryPerformanceCounter(&t1);
    if (gate == DOFG_ON) DofNote(draw ? drew : why);
    if (draw && drew == DOFN_DRAWN) {
        const float ms = g_dofQf.QuadPart ? (float)((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)g_dofQf.QuadPart) : 0.0f;
        ++g_dofDrawn;
        g_dofMs += ms;
        if (ms > g_dofMsMax) g_dofMsMax = ms;
        if (F < g_dofFMin) g_dofFMin = F;
        if (F > g_dofFMax) g_dofFMax = F;
        if (src == DOFF_SCENE) ++g_dofSceneFoc;
        if (src == DOFF_CLOSE) ++g_dofCloseFoc;  // v3.52 FX352
        if (DofDeepK(F) > 1.0f && !g_dofDeepSeen) {  // v3.70.1 DF3701: the first far-focus frame of a room
            static volatile LONG s_q;
            g_dofDeepSeen = 1;
            if (LogQuota(&s_q, 200))
                LogV("depth of field: stage %lX room %lX: a far focus (%.0f, over %.0f): the sharp band widened (%s: sharp from %.0f to %.0f, "
                     "v3.70's rule %.0f to %.0f; its steps spread x%.2f; [ScreenEffects] DofDeepFocus=0 = v3.70's rule)", room >> 16, room & 0xFFFF,
                     F, DOF_F_DEEP, kDofStrName[strength], DofSliceW(F, strength, DOF_NEAR, 1), DofSliceW(F, strength, DOF_FAR, 1),
                     F * DofGridR(kDofRamp[strength][DOF_NEAR].g[0]), F * DofGridR(kDofRamp[strength][DOF_FAR].g[0]), DofDeepS(F));
        }
        if (g_dofRadSph > 0 && !g_dofRadSeen) {  // v3.74 FR374: the radius rule's first frame in a room
            static volatile LONG s_q;
            g_dofRadSeen = 1;
            if (LogQuota(&s_q, 200))
                LogV("depth of field: stage %lX room %lX: the focus radius is active (focus %.0f, weight %.2f; sharp within %.0f of her "
                     "centre, the deepest blur from %.0f; %d sphere(s), %s; [ScreenEffects] DofRadius=0 = the depth rule alone)", room >> 16,
                     room & 0xFFFF, F, g_dofRadT, g_dofRadIn, g_dofRadOut, g_dofRadSph, kDofStrName[strength]);
            // v3.77 DU377 (staging\v377\NOTES_D_BUILD.md): the same frame's marking facts, verbose, once per room: did each sphere
            // draw, where the outermost one landed against her centre's depth, the read back and the walls' fill. No read back of
            // the stencil (none is trusted on the backend this is for): DofView=1 is the proof the spheres marked.
            static volatile LONG s_q2;
            if (LogQuota(&s_q2, 200)) {
                char hrs[160];
                int i, bad = 0;
                size_t k = 0;
                hrs[0] = 0;
                for (i = 0; i < DOF_SIDE_N && k + 12 < sizeof hrs; ++i)
                    if (g_dofRadHr[i] != S_FALSE && g_dofRadHr[i] != S_OK) {
                        sprintf_s(hrs + k, sizeof hrs - k, " %d:%08lX", i + 1, (unsigned long)g_dofRadHr[i]);
                        k = strlen(hrs), ++bad;
                    }
                LogV("depth of field: stage %lX room %lX: the focus radius's marking: top code %d everywhere, then %d sphere(s) drawn (%s%s); "
                     "the outermost drawn at screen x %.0f .. %.0f, y %.0f .. %.0f, z %.6f .. %.6f, her centre at view depth %.0f, z %.6f "
                     "(it should lie inside the z range); hole code %d at holeW %.0f; read back %s; the walls' fill %s%s, list 1: %d part(s)",
                     room >> 16, room & 0xFFFF, g_dofRadTop, g_dofRadDrawnN, bad ? "failed:" : "every draw S_OK", hrs, g_dofRadBox[0],
                     g_dofRadBox[1], g_dofRadBox[2], g_dofRadBox[3], g_dofRadBox[4], g_dofRadBox[5], g_dofRadHc[3],
                     DofDepthAt(g_dofRadHc[3], g_dofRadP22, g_dofRadP32), g_dofViewHoleCode, g_dofViewHoleW,
                     RbOff() ? "none (unprobed)" : g_dofRbBad || RbUnreliable() ? "not trusted (unprobed)" : "trusted",
                     kDofHfWhy[g_dofHfWhy], g_dofHfUnprobedNow ? " (unprobed: DofHoleFillUnprobed)" : "", g_dofHfParts);
            }
        }
        if (!g_dofFirstLogged++)
            Log("depth of field: first frame drawn (In Play %s / In Cutscenes %s, %s): focus %.0f (%s), %d slice(s), %d blurred band(s), %.2f ms; "
                "render targets %.1f MB; %s; depth feather %d%s", kDofRowName[rowPlay], kDofRowName[rowCut], kDofStrName[strength], F,
                kDofFocusName[src], nSlices, nDraws, ms, DofMb(g_dofVram),
                g_dofBlendWas > 0 ? "eased in (a quarter level a step)" : "whole levels (no blend shader: not eased in)",  // v3.47 DF347
                g_dofFeather, g_dofFeather <= 1 ? " (hard steps, v3.70.1: [ScreenEffects] DofFeather=1)" : g_dofDitherBad ?
                " (its dither texture could not be made: hard steps)" : " sub-steps a slice (a 4 x 4 dither)");  // v3.71 DF371
        if (g_dofLogN > 0) {
            --g_dofLogN;
            LogV("depth of field: frame %ld: focus %.0f (%s, target %.0f), %d slice(s), %d band(s), %.3f ms, phase %d", g_fxFrame, F,
                 kDofFocusName[src], pw, nSlices, nDraws, ms, phase);
        }
    }
}
// ---------------------------------------------------------------- v3.80 E4: the distance fog (BUILD_PLAN 4.1, fog_sim.h)
// Pass order in the frame: this hook (0x4EFBCA, after the world draw, before the light grid): FogFrame (the fog over the
// scene) -> DofFrame (its copy of the back buffer, so the fog blurs with the scene: D9) -> Item Shine / body marks; later
// the bloom / grade, the lens, the Filter and the HUD. The fog: FOG_SLICES depth-tested flat quads on the game's own target
// and depth (no target, viewport, texture or stencil of ours: fog_sim.h's header), every state saved and put back by
// DofCtxSave / DofCtxRestore (DofFrameC's handler: DofCtxRescue). It runs before DofFrame's early returns, so it works with
// In Play Off, and it runs the room's depth probe itself when depth of field does not (shared verdict: flat or player-only
// depth = no fog in this room, logged).
static float g_fogK;                     // the eased strength 0..1 (fog_sim.h FogEase)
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
// v3.81 F2: Complex Fog's frame: the wind (dt), the camera's yaw / pitch and the horizon from the game's view matrix 0xF4E720 and
// projection 0xF4E760 (flipY x proj; the same reads as Spirit Vision's depth fit, screenfx.inc). A fault: Complex off for the
// session (logged once). No usable projection: a flat band (gs 0); the drift and parallax still run
static void FogCplxFrame(FogCplxFrameT *cf, int n, int spec, float dt)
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
            for (ax = 0; ax < 2; ++ax) g_fogWind[i][st][ax] = FogCplxWindStep(g_fogWind[i][st][ax], i, n, st, ax, spec, dt);
            FogCplxOffset(i, n, st, g_fogWind[i][st], yaw, pitch, ys, &cf->off[i][st][0], &cf->off[i][st][1]);
        }
}
// v3.80 E4b: Fog Scatter (fog_sim.h FogScatPlan). It borrows depth of field's blur chain (g_dofFull -> half -> quarter -> eighth
// -> g_dofUp: DofChainReady / DofRunChain, the same targets, the same device-reset chain DofBeforeReset / DofDevCheck), so it
// owns no device object either. Any failure: Scatter off for the session, logged once; the fog and depth of field go on.
static int g_fogScatOff;                 // off for the session
static int g_fogScatMemSeen;             // the address space was too low to make the chain (logged once; tried again each frame)
static int g_fogScatRtFails;             // the chain's targets could not be made, frames in a row (3: off)
static unsigned g_fogScatN;              // frames drawn with Scatter (the first is logged)
static int g_fogScatWhyWas = -1;         // the last "not this frame" reason logged
static void FogScatFail(const char *why)
{
    if (g_fogScatOff) return;
    g_fogScatOff = 1;
    Log("fog: Fog Scatter off for this session: %s (the fog and depth of field are not affected)", why);
}
static void FogFail(const char *why)
{
    if (g_fogFailed) return;
    g_fogFailed = 1, g_fogK = 0.0f, g_fogWantsFill = 0;
    Log("fog: off for this session: %s (nothing is drawn from now on; depth of field is not affected)", why);
}
// the special filter in use (D10): FOGX_*
static int FogSpecNow(void)
{
    const int f = g_fxOn ? (int)g_fx[FX_FILTER] : FXF_NONE;
    return f == FXF_NV || f == FXF_NVMONO ? FOGX_NV : f == FXF_THERMAL ? FOGX_THERMAL : f == FXF_GHOST ? FOGX_SPIRIT :
           f == FXF_IRFILM ? FOGX_IR : FOGX_NONE;  // v3.81 F1: Infrared Vision (ini word "Infrared Film")
}
// the plan's quads over the game's target (its depth): 1 = drawn or skipped harmlessly, 0 = a draw failed
// v3.80 E4b: Fog Scatter over the fogged picture (inside FogDraw's saved context g_dofCtx, saved with pixel constant c0, which
// DofRunChain's 4-tap shader writes). 1 = drawn; 0 = not this frame (harmless). Every target, viewport and state goes back by
// FogDraw's DofCtxRestore (a fault: FogDraw's handler DofCtxRescue). States set: those of DofRunChain (FxBase, its shader, VS
// 0x444, textures 0..3, its targets and viewports) and the composite's (FxBase, PS 0, VS 0x144, texture 0, Z on / no write /
// GREATER, blend SRCCOLOR / ONE, COLORWRITE RGB): all in FxSave's lists.
// v3.81 F2: the composite is the bright pass (kPsFogScat over the widest blur's four taps, c0 .. c4: FogDraw saves c0 .. c4),
// SCREEN blend ONE / INVSRCCOLOR, a whole-screen quad first (Z off: the floor weight), then the depth-tested slices (each its
// weight in c3); VS 0x444. 1 + n draw calls (n = the slices with a weight).
static int FogScatterDraw(void *dev, const FogPlanT *pl, const FogScatT *sc, const FxSurfDesc8 *d, float p22, float p32, int *quads)
{
    const float w = (float)d->w, h = (float)d->h;
    Viewport8 full;
    float du, dv;
    int i, ok;
    *quads = 0;
    DofDevCheck(dev);  // (DofFrame does the same after us: with depth of field Off it never runs, so the fog checks the device)
    if (g_dofFailed) return FogScatFail("depth of field's render targets are off for this session"), 0;
    if (!DofBackFmtOk(d->fmt)) return FogScatFail("the back buffer's format cannot be copied"), 0;
    if (!(g_dofFull.tex && g_dofUp.tex && g_dofFull.w == (int)d->w && g_dofFull.h == (int)d->h && g_dofFull.fmt == d->fmt)) {
        const int mb = DofVaMarginMb();  // depth of field's own rule: no new targets under DOF_KEEP_MARGIN_MB of address space
        if (mb < DOF_KEEP_MARGIN_MB) {
            if (!g_fogScatMemSeen++)
                Log("fog: Fog Scatter acts as Off for now: the address space has %d MB left (under %d MB no blur targets are made; "
                    "logged once, tried again each frame)", mb, DOF_KEEP_MARGIN_MB);
            return 0;
        }
    }
    if (!DofShader(dev)) return FogScatFail("the 4-tap blur shader could not be made"), 0;
    if (!DofChainReady(dev, (int)d->w, (int)d->h, d->fmt)) {
        if (++g_fogScatRtFails >= 3) FogScatFail("its blur targets could not be made three times in a row");
        return 0;
    }
    g_fogScatRtFails = 0;
    if (FAILED(((FxCopyRects_t)VT(dev, DOFVT_COPYRECTS))(dev, g_dofCtx.rt, NULL, 0, g_dofFull.surf, NULL)))
        return FogScatFail("the fogged picture could not be copied (CopyRects)"), 0;
    g_dofCapOk = 0;  // (the scene copy and its levels now hold this frame, not the pause's: as DofDrawFrame's live frames)
    ok = DofRunChain(dev, g_dofCtx.ds);
    if (!DofTargetBack(dev, g_dofCtx.rt, g_dofCtx.ds, &g_dofCtx.sv.vp)) ok = 0;
    if (!ok) return FogScatFail("its blur chain could not be drawn"), 0;
    full.x = full.y = 0, full.w = d->w, full.h = d->h, full.minZ = g_dofCtx.sv.vp.minZ, full.maxZ = g_dofCtx.sv.vp.maxZ;
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &full);  // (the fog's quads were drawn over FxSave's whole-target viewport too)
    if (!FogScatShader(dev)) return FogScatFail("its bright-pass shader could not be made"), 0;
    FxBase(dev);                                  // stages CLAMP, LINEAR (the shader reads all four)
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_fogScatPs);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444);
    DofTex4(dev, g_dofUp.tex);                    // the widest blur (the eighth, up to quarter size)
    DofPsc0(dev);
    DofPsc(dev, 1, sc->th, sc->th, sc->th, 0.0f);  // (at least FOG_SCAT_TH; above the fog's own luma)
    DofPsc(dev, 4, 0.299f, 0.587f, 0.114f, 0.0f);  // the luma weights
    DofPsc(dev, 2, FOG_SCAT_GAIN * 0.25f, FOG_SCAT_GAIN * 0.25f, FOG_SCAT_GAIN * 0.25f, 0.0f);
    du = g_dofUp.w > 0 ? sc->spread / (float)g_dofUp.w : 0.0f, dv = g_dofUp.h > 0 ? sc->spread / (float)g_dofUp.h : 0.0f;
    DofRs(dev, 7 /*ZENABLE*/, 0);                 // the floor: everywhere (lamps near her glow too)
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
    DofRs(dev, 19 /*SRCBLEND*/, 2 /*ONE*/);       // screen: out = dst + glow x (1 - dst), never clips
    DofRs(dev, 20 /*DESTBLEND*/, 4 /*INVSRCCOLOR*/);
    if (sc->base * 255.0f >= 0.5f) {
        DofPsc(dev, 3, 0.5f * sc->tint[0] * sc->base, 0.5f * sc->tint[1] * sc->base, 0.5f * sc->tint[2] * sc->base, 0.0f);  // (x 2 in the shader)
        ok = SUCCEEDED(FogQuad4Z(dev, w, h, 0.0f, du, dv));
        ++*quads;
    }
    DofRs(dev, 7 /*ZENABLE*/, 1);                 // the depth part: the same slices as the fog's
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);
    for (i = 0; i < pl->n && i < sc->n && ok; ++i) {
        float z;
        if (sc->g[i] * 255.0f < 0.5f || !FogQuadZ(pl->w[i], p22, p32, &z)) continue;
        DofPsc(dev, 3, 0.5f * sc->tint[0] * sc->g[i], 0.5f * sc->tint[1] * sc->g[i], 0.5f * sc->tint[2] * sc->g[i], 0.0f);
        ok = SUCCEEDED(FogQuad4Z(dev, w, h, z, du, dv));
        ++*quads;
    }
    if (!ok) return FogScatFail("a glow quad could not be drawn"), 0;
    return 1;
}
// v3.81 F1: + lamp (Infrared Vision's black falloff, NULL: none), drawn after the fog's slices with the same states; + guard
// (dof_sim.h DofFogHoleGuard): the pixels with no scene depth are marked in depth of field's top stencil bits first (the fill's
// own mark quad, DOF_HF_M1) and every slice tests NOTEQUAL that mark, so a closed room's unfilled walls stay unfogged instead
// of one flat sheet; the bits are cleared again (DofStDisarm; the restore and the fault handler clean them too). No Scatter
// in a guarded frame (its blur would glow over the unfogged holes)
// v3.81 F2: + cf (Complex Fog's frame, NULL: Simple): the fog's slices become noise strips (FogCplxStrip, the same count, the
// same depths and alphas at most; the guard and the lamp as before; the lamp stays flat black)
static int FogDraw(void *dev, const FogPlanT *pl, unsigned rgb, const FogScatT *sc, const FogPlanT *lamp, int guard,
                   const FogCplxFrameT *cf, int *quads, int *scQuads)
{
    FxSurfDesc8 d;
    float p22, p32, w, h, zh = 0.0f;
    int i, ok = 1, pass;
    *quads = *scQuads = 0;
    if (guard) sc = NULL;
    __try {
        p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 1;
    }
    if (!DofCtxSave(dev, &g_dofCtx, sc ? 5 : 0)) return 1;  // a failed query: skipped (nothing changed yet); F2: c0 .. c4 for Scatter
    if (!g_dofCtx.rt || !g_dofCtx.ds || FAILED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)) || d.w < 64 || d.h < 64) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("fog", "no target or depth-stencil surface at 004EFBCA (frame %ld): not drawn", g_fxFrame);
        DofCtxRestore(dev);
        return 1;
    }
    w = (float)d.w, h = (float)d.h;
    if (guard) {  // v3.81 F1: only on a depth-stencil with 8 stencil bits (or a format not known here: tried, as depth of field)
        FxSurfDesc8 zd;
        memset(&zd, 0, sizeof zd);
        zh = DofDepthAt(DOF_HOLE_W, p22, p32);
        if (FAILED(((FxGetDesc_t)VT(g_dofCtx.ds, 8))(g_dofCtx.ds, &zd)) || DofStencil8(zd.fmt) == 0 || !(zh > 0.0f && zh < 1.0f)) guard = 0;
    }
    if (guard) {
        DofStArm(&g_dofCtx.sv.vp, w, h, -1e9f, 1e9f);  // DF343-001: cleaned below, by DofCtxRestore and by the fault handler
        if (!DofStencilClean(dev, w, h, -1e9f, 1e9f) ||
            !DofHfMarkQuad(dev, w, h, zh, 8 /*ALWAYS*/, DOF_HF_M1, 3 /*REPLACE*/, 1 /*KEEP*/)) {  // M1 = no scene depth
            static volatile LONG s_q;
            if (LogQuota(&s_q, 3)) LogAnomaly("fog", "the holes' stencil mark failed: this frame not drawn (frame %ld)", g_fxFrame);
            DofCtxRestore(dev);
            return 1;
        }
    }
    DofFlatStates(dev);                           // FxBase (no stencil, no fog, no alpha test), stage 0 = the diffuse colour
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);      // RGB (the back buffer's alpha untouched)
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);      // SH4's depth runs backwards: the quad passes where the scene lies beyond it
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
    DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    if (guard) {  // v3.81 F1: the slices skip the marked holes (read only: write mask 0, every op KEEP)
        DofRs(dev, 52 /*STENCILENABLE*/, 1);
        DofRs(dev, 56 /*STENCILFUNC*/, 6 /*NOTEQUAL*/);
        DofRs(dev, 57 /*STENCILREF*/, DOF_HF_M1 << DOF_STENCIL_SHIFT);
        DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
        DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);
        DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
    }
    for (pass = 0; pass < 2 && ok; ++pass) {  // v3.81 F1: 0 the fog, 1 Infrared Vision's lamp (black)
        const FogPlanT *p = pass ? lamp : pl;
        const DWORD col = pass ? FOG_IR_RGB : rgb & 0xFFFFFFu;
        const int strips = !pass && cf;  // v3.81 F2: Complex Fog's noise strips (the lamp stays flat)
        if (!p) continue;
        if (strips) FogCplxStates(dev, 1);
        for (i = 0; i < p->n && ok; ++i) {
            float z;
            if (!p->b8[i] || !FogQuadZ(p->w[i], p22, p32, &z)) continue;  // (beyond the far plane or before the near one: none)
            ok = strips ? SUCCEEDED(FogCplxStrip(dev, w, h, z, p->b8[i], col, cf, i, p->n))
                        : SUCCEEDED(DofQuadZ(dev, w, h, z, (DWORD)p->b8[i] << 24 | col, -1e9f, 1e9f));
            ++*quads;
        }
        if (strips) FogCplxStates(dev, 0);
    }
    if (guard) DofStDisarm(dev);  // v3.81 F1: our bits back to zero (a failed cleanup is logged there; DofCtxRestore tries again)
    if (ok && sc) {  // v3.80 E4b: its own fault path: Scatter off, the fog (already drawn) and depth of field go on
        __try {
            if (!FogScatterDraw(dev, pl, sc, &d, p22, p32, scQuads)) *scQuads = -1;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            DofCtxRescue(dev, &g_dofCtx);  // the saved target, viewport and states (then the restore below has nothing left)
            *scQuads = -1;
            FogScatFail("a fault inside its draw");
        }
    }
    DofCtxRestore(dev);
    return ok;
}
static void FogFrame(void *dev)
{
    const int lv = FogRowGet(0);
    int phase, play, capture, roomDrawn, r302, gate, gpu, spec, quads = 0, gateLv, cplx;
    DWORD room;
    float dt, pw = 0.0f, fig[2][2], specK = 1.0f;
    int figOk = 0, playerOk = 0;
    Viewport8 vp;
    LARGE_INTEGER t0, t1;
    spec = FogSpecNow();
    cplx = FxrFogStyle() == FXR_STYLE_COMPLEX && !g_fogCplxOff;  // v3.81 F2: Fog Style
    gateLv = FogGateLevel(lv, spec);  // v3.81 F1: Infrared Vision's lamp draws with the Fog row Off too
    if (g_fxOn && g_fx[FX_FILTER] == FXF_SKETCH && gateLv != FOG_OFF) {  // v3.83 FL (E2): no Refined fog under Memo Sketch (Simple
        static int s_skLogged;  // or Complex), as if the Fog row were Off: far edges exist for its edge passes to find (the fog
        if (!s_skLogged++)      // flattened everything past its start to one tone: no line); the Fog rows keep their values
            Log("fog: Memo Sketch draws: no fog under it (its edge passes need the far walls' steps; the Fog rows keep their values)");
        gateLv = FOG_OFF;
    }
    g_fogWantsFill = 0;
    if (gateLv == FOG_OFF || g_fogFailed) {  // Off: nothing read, nothing drawn (depth of field exactly as v3.79)
        g_fogK = 0.0f, g_fogLastT = 0;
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
        if (room != g_fogRoom) g_fogRoom = room, g_fogElig = 0, g_fogGateWas = -1, g_fogRoomOff = 0, g_fogGuardWas = -1;
    }
    gpu = BgGpuLevel();
    gate = FogGateSpirit(FogGate(gateLv, play, phase, roomDrawn, r302, g_dofProbeState, gpu >= BGG_OFF, g_fogFailed),
                         spec == FOGX_SPIRIT && !cplx);  // v3.81 F2: Complex's layers draw under Spirit Vision (BUILD_PLAN 3)
    if (gate == FOGG_SPIRIT && !g_fogSpiritSeen) {  // v3.80 E4b: once a session (as depth of field's DF359 line)
        g_fogSpiritSeen = 1;
        Log("fog: Spirit Vision draws: the fog keeps out of it (its edge pass would turn the fog's depth steps into lines; depth of "
            "field keeps out too; the Fog row says \"Not with Spirit Vision.\")");
    }
    if (gate == FOGG_PROBEWAIT || gate == FOGG_ON || FogGateSoft(gate)) {
        if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &vp)) || !FxOnBackBuffer(dev)) return;
        playerOk = DofPlayer(&vp, &pw, fig, &figOk);
    }
    if (gate == FOGG_PROBEWAIT) {  // depth of field's probe only runs while its gate is on: with In Play Off the fog runs it
        const int dofGate = DofGateSpirit(DofGateRows(DofPlayGet(), DofCutGet(), play, phase, roomDrawn, r302),
                                          DofSpiritNow(), g_dofSpiritKeep);
        ++g_fogElig;
        if ((dofGate != DOFG_ON || g_dofFailed) && playerOk && pw > DOF_F_NOFOCUS && !capture && !GtFadeLiveNow() &&
            g_fogElig >= (unsigned)DOF_PROBE_AFTER * (unsigned)(1 + g_dofProbeTries)) {
            float figc[2][2];
            memcpy(figc, fig, sizeof figc);
            DofProbeStep(dev, room, pw, figc, figOk, &vp, "fog");
            gate = FogGateSpirit(FogGate(gateLv, play, phase, roomDrawn, r302, g_dofProbeState, gpu >= BGG_OFF, g_fogFailed), 0);
        }
    }
    g_fogWantsFill = FogGateDraws(gate);  // v3.81 F1: DofFrame asks the next room draw for the walls' capture (one frame late)
    if (gate != g_fogGateWas) {  // each change of reason once per room (verbose; the room-off one always)
        static volatile LONG s_q, s_q2;
        if (gate == FOGG_ROOMOFF) {
            g_fogRoomOff = 1;
            if (LogQuota(&s_q2, 30))
                Log("fog: stage %lX room %lX: off in this room: the depth probe found %s (flat or player-only depth; the Fog row "
                    "says \"Not available in this room.\")", room >> 16, room & 0xFFFF, kDofProbeName[g_dofProbeVerdict]);
        } else if (LogQuota(&s_q, 300)) {
            LogV("fog: stage %lX room %lX: %s", room >> 16, room & 0xFFFF, kFogWhy[gate]);
        }
        g_fogGateWas = gate;
    }
    g_fogK = FogEase(g_fogK, gate, dt);
    if (!(g_fogK > 0.0f) || !roomDrawn || g_dofProbeState != 1 || gpu >= BGG_OFF || !(gate == FOGG_ON || FogGateSoft(gate))) return;
    g_bgGpuDofStamp = g_bgFrameNo;  // (the GPU ladder's depth levels are useful while the fog draws)
    {
        static FogPlanT s_pl;  // (game thread only)
        static FogScatT s_sc;
        static FogPlanT s_lamp;  // v3.81 F1: Infrared Vision's lamp
        static FogCplxFrameT s_cf;  // v3.81 F2
        const FogCplxFrameT *cf = NULL;
        const FogScatT *sc = NULL;
        const FogPlanT *lamp = NULL;
        unsigned rgb;
        int scQuads = 0, scat = FogRowGet(3), scWhy = 0, guard, closed;
        const int nSl = gpu >= BGG_HALF ? FOG_SLICES_HALF : FOG_SLICES;
        rgb = FogColour(FogRowGet(2), room >> 16, spec, &specK);
        if (cplx) specK = FogCplxSpecK(spec);  // v3.81 F2: the layers x the same FOGX k (Spirit Vision 0.35, its pale tint)
        if (cplx)
            FogCplxPlan(lv, FogRowGet(1), playerOk ? pw : 0.0f, g_fogK * specK, nSl, &s_pl);
        else
            FogMakePlan(lv, FogRowGet(1), playerOk ? pw : 0.0f, g_fogK * specK, nSl, &s_pl);  // (Fog Off under Infrared Vision: n 0)
        if (spec == FOGX_IR && FogIrLampPlan(playerOk ? pw : 0.0f, g_fogK, nSl, &s_lamp)) lamp = &s_lamp;
        if (s_pl.n <= 0 && !lamp) return;
        // v3.81 F1 (NOTES_B 1, the One Truth room's hard line): the walls' depth fill BEFORE the slices (it ran only inside DofFrame,
        // after the fog, and not at all with depth of field Off). Strictly sequential: DofHfRun saves and puts back g_dofCtx itself,
        // then FogDraw saves its own. DofFrame skips its call this frame (g_dofHfDoneFrame)
        DofHfRun(dev, room, 0, 0, 1);
        g_dofHfDoneFrame = g_fxFrame;
        closed = g_dofHoleProbed ? DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles) == DOFH_WALL : DofHfKnownClosed((unsigned long)room);
        guard = DofFogHoleGuard(closed, g_dofHfWhy, g_dofHfParts);
        if (guard != g_fogGuardWas) {
            static volatile LONG s_q;
            if (LogQuota(&s_q, 60))
                LogV("fog: stage %lX room %lX: %s%s", room >> 16, room & 0xFFFF, guard ? "a closed room: its no-depth walls are left "
                     "unfogged (no Scatter) while the walls' depth fill is " : "no stencil guard: the walls' depth fill is ",
                     (unsigned)g_dofHfWhy < DOFHF_N ? kDofHfWhy[g_dofHfWhy] : "?");
            g_fogGuardWas = guard;
        }
        // v3.80 E4b: Scatter only in live play (not while the paused scene is kept for the Effects page, not in the eased
        // fade of a cut-scene / the pause), not at the GPU ladder's level 1+ (it doubles the blur's cost), not once failed
        if (scat != FOGS_OFF && !g_fogScatOff) {
            scWhy = gate != FOGG_ON ? 1 : capture || FxPageShown() ? 2 : gpu >= BGG_HALF ? 3 : !FogScatPlan(&s_pl, scat, spec, rgb, &s_sc) ? 4 : 0;
            if (!scWhy) sc = &s_sc;
            if (scWhy != g_fogScatWhyWas) {
                static const char *const kW[5] = { "drawn", "the fog is fading (a cut-scene or the pause)", "the paused scene is shown",
                    "the GPU ladder sheds it (level 1+)", "this filter has no glow (Thermal / Spirit / Infrared Vision)" };
                static volatile LONG s_q;
                if (LogQuota(&s_q, 60)) LogV("fog: Fog Scatter %s: %s", kFogScatName[scat], kW[scWhy]);
                g_fogScatWhyWas = scWhy;
            }
        }
        if (cplx && s_pl.n > 0) DofDevCheck(dev);  // v3.81 F2: a new device forgets the old one's noise first (idempotent)
        if (cplx && s_pl.n > 0 && FogNoiseTex(dev)) {  // v3.81 F2 (no noise texture on this device: Simple, logged once there)
            FogCplxFrame(&s_cf, s_pl.n, spec, dt);
            if (!g_fogCplxOff) cf = &s_cf;
        }
        if (!FogDraw(dev, &s_pl, rgb, sc, lamp, guard, cf, &quads, &scQuads)) {
            FogFail("a fog quad could not be drawn");
            return;
        }
        QueryPerformanceCounter(&t1);
        ++g_fogDrawnN;
        if (!g_fogFirst++) {
            const FogPlanT *lg = s_pl.n > 0 ? &s_pl : &s_lamp;  // v3.81 F1: Fog Off under Infrared Vision: the lamp's depths
            Log("fog: first frame drawn (Fog %s, Density %s, Colour %s%s, %s%s): %d quad(s) from view depth %.0f to %.0f (her depth %.0f), "
                "%.2f ms", kFogName[lv], kFogDenName[FogRowGet(1)], kFogColName[FogRowGet(2)],
                FogRowGet(2) == FOGC_WORLD ? " (this world's tint)" : "", kFogSpecName[spec], lamp ? ", its lamp's black falloff" : "",
                quads, lg->n > 0 ? lg->w[0] : 0.0f, lg->n > 0 ? lg->w[lg->n - 1] : 0.0f, pw,
                g_dofQf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)g_dofQf.QuadPart : 0.0);
        }
        if (cf && !g_fogCplxN++)
            Log("fog: Complex Fog: first frame drawn: %d noise strip(s) of %d rows (the same draw calls as Simple), from view depth %.0f "
                "to %.0f, %s (%s)", s_pl.n, FOG_CPLX_ROWS, s_pl.w[0], s_pl.w[s_pl.n - 1], s_cf.gs ? "thick below the horizon" :
                "flat bands (no horizon)", kFogSpecName[spec]);
        if (sc && scQuads > 0 && !g_fogScatN++)
            Log("fog: Fog Scatter %s: first frame drawn: %d glow quad(s) over depth of field's blur chain (%dx%d copy; ours now %.1f MB), "
                "bright pass sat((blur - %.2f) x %.0f), screen blend, weight %.2f near .. %.2f beyond the last slice (%s)", kFogScatName[scat],
                scQuads, g_dofFull.w, g_dofFull.h, DofMb(g_dofVram), s_sc.th, FOG_SCAT_GAIN, s_sc.base, s_sc.top, kFogSpecName[spec]);
    }
}
static void BmMarkFrame(void *dev);  // v3.62 HB362: bodymask.inc (included later): the bodies' stencil marks for the enemy bars
static int g_bmFaults;               // v3.62 HB362: bodymask.inc (the same)
static void __cdecl DofFrameC(void)
{
    void *dev = DEV;
    if (!g_dofOn || !dev) return;
    if (InterlockedExchange(&g_dofIn, 1)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("depth of field", "the frame hook was entered again while it ran: skipped");
        return;
    }
    BgPush(BGC_DOF);
    __try {  // v3.80 E4: the fog first (D9: it blurs with the scene), with its own fault path (depth of field keeps running)
        FogFrame(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DofCtxRescue(dev, &g_dofCtx);  // the saved target, states and viewport (the fog holds nothing else)
        FogFail("a fault inside the fog's frame");
    }
    __try {
        DofFrame(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DofCtxRescue(dev, &g_dofCtx);  // DF343-001/001b: the saved target, the stencil cleanup, the states, before off
        DofFail("a fault inside the frame", E_FAIL);
    }
    BgPop();
    InterlockedIncrement(&g_dofHfSeq);  // v3.72.2 DH3722: the captures of this frame are used up (an in-between picture: stale)
    BgPush(BGC_ITEMS);  // v3.60 FQ360: Item Shine's see-through marks, here before the light grid (items.inc SpMarkFrame)
    __try {
        SpMarkFrame(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_spMkN = 0, g_spMkFaults = 3;  // off for the session; g_spMkOn stays: the HUD call still clears our bit
        Log("items: the see-through marks faulted: off for this session (items behind collision stay hidden, as v3.59)");
    }
    __try {  // v3.62 HB362: the bodies in front of the enemy bars (bodymask.inc; BGC_ITEMS timing, as Item Shine's marks)
        BmMarkFrame(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_bmFaults = 3;  // off for the session; its marked flag stays: the HUD call still clears the bits
        Log("hud bars: the body marks faulted: off for this session (the enemy bars draw over the bodies, as v3.61)");
    }
    BgPop();
    InterlockedExchange(&g_dofIn, 0);
}
static void GtLateAfterDof(void);  // v3.69 DF369: teleport.inc
static __declspec(naked) void hkDofGrid(void)  // 4EFBCA: was `call 55DD80` (no arguments; the caller tests its eax)
{
    __asm {
        pushad
        pushfd
        call DofFrameC
        call GtLateAfterDof  // v3.69 DF369: Ghost Teleport's clean fade after the blur and the marks
        popfd
        popad
        jmp dword ptr [g_dofGridFn]
    }
}

// ---------------------------------------------------------------- v3.61 DF361: the preview's depth for a still picture
// USER_FEEDBACK_v360 issue 5 ("Depth of Field ... shows in the foreground, not the background"): v3.44 .. v3.60 marked a
// picture backdrop (the stock picture, yours, PreviewImage; the title scene) with the fixed floor card (DofCardG), which put
// the focus on whatever lay at 52 .. 70 % of the height and blurred the user's Eileen as the near side. Now the picture's
// own heat layer (its bodies) gives the depth: the subject sharp, the background blurred (dofpic_sim.h DfpBuild); the
// title scene's figure the same from its triangles. The map is built on the CPU once a picture (or a screen size), kept as
// a MANAGED texture while the page is open (released when it closes: DofPicFree, preview.inc PvFrameEnd), and drawn each
// preview frame into the band target the marking reads (DofMarkFromBand), aspect-filled as the backdrop is. The game's
// own hallway (no picture of ours) keeps the floor card.
#include "pvlayer_sim.h"  // the F7 set's layer files (check / decode; guarded: preview.inc includes it too)
#include "dofpic_sim.h"
#include "pvshadow_sim.h"  // v3.62 PV362: PvDofPrevOn (QA 16: Cut-scenes blurs no gameplay picture on the Effects pages)
enum { DFPB_CARD, DFPB_PIC, DFPB_SCENE };  // what the backdrop is (preview.inc PvDofBack)
static int PvDofBack(const char **picPath, UINT *pw, UINT *ph);   // preview.inc: this frame's backdrop (DFPB_*)
static int PvDofFigure(float *xy, int maxV);                       // preview.inc: the title scene's figure triangles (screen pixels)
enum { DFPS_HEAT, DFPS_GUESS, DFPS_SCENE, DFPS_N };
static const char *const kDfpSrc[DFPS_N] = { "the heat layer's bodies", "no heat layer: a person in the middle", "the scene's figure" };
#define DFP_FIG_MAX 512  // the title scene's figure vertices read (it has fewer: preview_sim.h PV_FIG_MAX 240)
typedef struct { void *tex, *dev; int back, src, failed; UINT w, h, sw, sh; DWORD stamp; char path[MAX_PATH]; DfpInfo info; } DofPicT;
static DofPicT g_dofPic;
static volatile LONG g_dofPicQ;
static void DofPicFree(void)  // the page closed (preview.inc PvFrameEnd) or another picture: released (an older device's: forgotten)
{
    if (g_dofPic.tex && g_dofPic.dev == DEV) {
        __try {
            ((Release_t)VT(g_dofPic.tex, VT_RELEASE))(g_dofPic.tex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    memset(&g_dofPic, 0, sizeof g_dofPic);
}
// the picture's heat layer as a body mask (w x h bytes, malloc'd; NULL: none usable). The layer is checked as the page's
// own (pvlayer_sim.h PvlCheck: kind, size, the picture's stamp, CRC, runs)
static unsigned char *DofPicHeatMask(const char *picPath, UINT w, UINT h, DWORD stamp)
{
    char path[MAX_PATH];
    unsigned char *buf = NULL, *mask = NULL;
    unsigned int *px = NULL;
    HANDLE f;
    DWORD sz, got = 0;
    if (!stamp || !PvlPath(picPath, PVLK_HEAT, path, sizeof path)) return NULL;
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    sz = GetFileSize(f, NULL);
    if (sz != INVALID_FILE_SIZE && sz >= PVL_HDR && (size_t)sz <= PvlMaxBytes(w, h) && (buf = (unsigned char *)malloc(sz)) != NULL &&
        (!ReadFile(f, buf, sz, &got, NULL) || got != sz))
        got = 0;
    CloseHandle(f);
    if (buf && got == sz && PvlCheck(buf, sz, PVLK_HEAT, w, h, stamp) == PVLR_OK && (px = (unsigned int *)malloc((size_t)w * h * 4u)) != NULL &&
        PvlDecode(buf, sz, (unsigned char *)px, (int)(w * 4u)) && (mask = (unsigned char *)malloc((size_t)w * h)) != NULL)
        DfpMaskFromHeat(px, (int)w, (int)h, mask);
    free(buf);
    free(px);
    return mask;
}
// the band indices (w x h) into a MANAGED A8R8G8B8 texture (alpha = DfpAlpha, colour black); NULL: not made
static void *DofPicTex(void *dev, const unsigned char *idx, UINT w, UINT h)
{
    void *t = NULL;
    struct { int pitch; BYTE *bits; } lr;
    UINT x, y;
    if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, w, h, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &t)) || !t) return NULL;
    if (FAILED(((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) {
        ((Release_t)VT(t, VT_RELEASE))(t);
        return NULL;
    }
    for (y = 0; y < h; ++y) {
        DWORD *row = (DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch);
        for (x = 0; x < w; ++x) row[x] = DfpAlpha(idx[(size_t)y * w + x]) << 24;
    }
    ((SpUnlock_t)VT(t, 17))(t, 0);
    return t;
}
// builds the map for the backdrop (picture: picPath w x h with its stamp; scene: sw x sh, the map at half that). 1 = made
static int DofPicBuild(void *dev, int back, const char *picPath, UINT w, UINT h, DWORD stamp, UINT sw, UINT sh)
{
    LARGE_INTEGER t0, t1, qf;
    unsigned char *mask = NULL, *idx = NULL;
    int *work = NULL, ok = 0;
    DofPicFree();
    g_dofPic.dev = dev, g_dofPic.back = back, g_dofPic.stamp = stamp, g_dofPic.sw = sw, g_dofPic.sh = sh, g_dofPic.failed = 1;
    if (picPath) strcpy_s(g_dofPic.path, sizeof g_dofPic.path, picPath);
    if (back == DFPB_SCENE) {  // the scene's map at half the screen (smaller still past 1920 x 1080 texels)
        w = sw / 2, h = sh / 2;
        while ((unsigned long long)w * h > PVL_MAX_PIX) w /= 2, h /= 2;
    }
    g_dofPic.w = w, g_dofPic.h = h;
    if (w < 16 || h < 16 || (unsigned long long)w * h > PVL_MAX_PIX) return 0;
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    if (back == DFPB_SCENE) {
        static float s_xy[2 * DFP_FIG_MAX];
        const int n = PvDofFigure(s_xy, DFP_FIG_MAX);
        if (n >= 3 && (mask = (unsigned char *)calloc((size_t)w * h, 1)) != NULL) DfpTriMask(s_xy, n, (float)sw, (float)sh, mask, (int)w, (int)h);
        g_dofPic.src = DFPS_SCENE;
    } else {
        mask = DofPicHeatMask(picPath, w, h, stamp);
        g_dofPic.src = mask ? DFPS_HEAT : DFPS_GUESS;
    }
    if ((idx = (unsigned char *)malloc((size_t)w * h)) != NULL && (work = (int *)malloc(DfpWorkInts((int)w, (int)h) * sizeof(int))) != NULL &&
        DfpBuild(mask, (int)w, (int)h, work, idx, &g_dofPic.info))
        ok = (g_dofPic.tex = DofPicTex(dev, idx, w, h)) != NULL;
    if (g_dofPic.src == DFPS_SCENE && g_dofPic.info.subject < 0) g_dofPic.src = DFPS_GUESS;  // (no figure drawn: the guess)
    free(mask), free(idx), free(work);
    QueryPerformanceCounter(&t1);
    g_dofPic.failed = !ok;
    if (LogQuota(&g_dofPicQ, 30)) {
        const DfpInfo *i = &g_dofPic.info;
        if (!ok)
            Log("depth of field: the preview's depth for %s could not be made (%ux%u): the sample depth instead", back == DFPB_SCENE ?
                "SH4 Refined's scene" : picPath, w, h);
        else
            Log("depth of field: the preview's depth for %s: %s (%d bod%s; the subject %d..%d x %d..%d, her feet at %.0f %% of the height): "
                "she stays sharp, the background blurs; %ux%u, %.1f ms", back == DFPB_SCENE ? "SH4 Refined's scene" : picPath,
                kDfpSrc[g_dofPic.src], i->blobs, i->blobs == 1 ? "y" : "ies", i->s.x0, i->s.x1, i->s.y0, i->s.y1,
                100.0f * i->footY / (float)h, w, h, qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0);
    }
    return ok;
}
// DofFxPreview (the card case): the backdrop's own depth into g_dofBand (w x h, the screen), with no depth buffer bound.
// 1 = drawn; 0 = none here (the game's hallway, or the map could not be made): the caller draws the floor card
static int DofPicBand(void *dev, float w, float h, void *gameDs)
{
    const char *path = NULL;
    UINT pw = 0, ph = 0;
    DWORD stamp = 0;
    float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
    const int back = PvDofBack(&path, &pw, &ph);
    if (back == DFPB_CARD) return 0;
    if (back == DFPB_PIC && (!path || !path[0] || !pw || !ph)) return 0;
    // (made again for another backdrop, picture, size or device; the page's closing releases it, so a new F7 set or a
    // switch between yours and the shipped picture, both decided at a page opening, is always read afresh)
    if (g_dofPic.dev != dev || g_dofPic.back != back || (back == DFPB_PIC && (g_dofPic.w != pw || g_dofPic.h != ph || strcmp(g_dofPic.path, path))) ||
        (back == DFPB_SCENE && (g_dofPic.sw != (UINT)w || g_dofPic.sh != (UINT)h))) {
        if (back == DFPB_PIC) {  // the picture's stamp (its DDS header): its layer must carry it
            unsigned char hdr[128];
            DWORD g = 0;
            PvlU32 fw = 0, fh = 0;
            HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            if (f != INVALID_HANDLE_VALUE) {
                if (ReadFile(f, hdr, sizeof hdr, &g, NULL)) stamp = PvlPicStamp(hdr, g, &fw, &fh);
                CloseHandle(f);
            }
            if (stamp && (fw != pw || fh != ph)) stamp = 0;  // (the file changed since its texture was made: no layer fits)
        }
        if (g_dofPic.dev != dev) memset(&g_dofPic, 0, sizeof g_dofPic);  // (an older device's texture went with it)
        DofPicBuild(dev, back, path, pw, ph, stamp, (UINT)w, (UINT)h);
    }
    if (g_dofPic.failed || !g_dofPic.tex || !DofTarget(dev, &g_dofBand, gameDs)) return 0;
    if (back == DFPB_PIC) {  // aspect-filled as FxBackdropC draws the picture
        const float a = w / h, b = (float)pw / (float)ph;
        if (b > a) u0 = 0.5f - 0.5f * a / b, u1 = 1.0f - u0;
        else v0 = 0.5f - 0.5f * b / a, v1 = 1.0f - v0;
    }
    FxBase(dev);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0xF);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    FxSampler(dev, g_dofPic.tex, 0, 0);  // linear: a body's edge eases over one picture texel (between two codes)
    FxRect(dev, 0xFFFFFFFFu, 0.0f, 0.0f, w, h, u0, v0, u1, v1);
    g_dofBandCard = 0;  // (the band holds the picture's depth now, not the card)
    return 1;
}

// ---------------------------------------------------------------- the Screen Effects page's preview (v3.44 DF344)
// screenfx.inc FxBackdropFilter, on the Screen Effects page, right after its backdrop (the paused scene or preview.dds /
// the stock hallway) and before bloom / grading / the lens, the noise and the filter (the game's own order: our frame
// hook runs before all of them). Over the whole picture (no split line: as the page's other effects): the picture on
// screen is copied and blurred; where it blurs comes from the pause's depth map when the picture is that pause
// (g_fxPrevPause) and the pause had one, else from the sample depth (the floor plane: far at the top, near at the bottom).
static int DofMode(int *why)
{
    DofPrevIn in;
    in.previewOn = g_dofPrevOn;
    in.hook = g_fxPrevHook;
    in.failed = g_dofFailed;
    in.pausedGame = FxGameplay() && *(volatile int *)0xFD5C20 == 2 && g_fxPrevPause;
    in.haveCopy = g_dofCapOk && g_dofCapFrame == g_dofCapSeen && g_dofFull.tex && g_dofUp.tex && g_dofFull.w == (int)FxW() && g_dofFull.h == (int)FxH();
    in.haveDepth = g_dofBandOk && g_dofBand.tex && g_dofBandW == g_dofFull.w && g_dofBandH == g_dofFull.h;
    in.spirit = !g_dofSpiritKeep && g_fx[FX_FILTER] == FXF_GHOST && GvEdgesOk();  // v3.59 DF359: the page's Filter, as in play
    return DofPreviewMode(&in, why);
}
static void DofFxPreview(void)
{
    static int s_was = 0;
    void *dev = DEV;
    int why, mode, ok = 1, draws = 0;
    // v3.62 PV362 (USER_FEEDBACK_v361 QA 16, the user's log 20:56:22: Cut-scenes drew the preview's blur): the preview
    // follows the setting: Always on every Effects page; Off none (was: != DOF_OFF).
    // v3.64 DP364 (QA 12 "DoF Cut-scenes still blurs"): v3.62 kept Cut-scenes' blur on the Depth of Field page, and that page
    // is where the user looked each time (the logs: its Cut-scenes line 0x7563 drawn, then "the Screen Effects preview: the
    // paused scene with its depth map"). Cut-scenes now blurs no preview, that page included; hidden DofCutDemo=1: v3.62's.
    const int dofPage = (g_pending >= 0 ? g_pending : g_lpage) == LP_DOF;
    // v3.71 DF371: the row the preview shows (dof_sim.h DofPrevRow): on Effects > Depth of Field with the cursor on In Cutscenes,
    // In Cutscenes' strength; else In Play's (Off: no blur). Was PvDofPrevOn (Always everywhere; Cut-scenes none).
    const int prow = g_dofRows ? DofPrevRow(DofPlayGet(), DofCutGet(), dofPage, dofPage ? ActiveCursor() : -1, g_dofCutDemo) : 0;
    const int on = prow > 0;
    {
        static int s_cutWas = -1;
        static volatile LONG s_q;
        const int cutOff = g_dofRows && !DofPlayGet() && DofCutGet() && !on;  // v3.64 DP364 (was: && !dofPage)  // v3.71 DF371: In Play Off, In Cutscenes on
        if (cutOff != s_cutWas) {
            if (cutOff && LogQuota(&s_q, 20))  // v3.64 DP364: the words  // v3.71 DF371: the rows (logcheck DOF_PVCUT reads both)
                LogV("depth of field: the Screen Effects preview: no blur here (In Play Off: In Cutscenes %s shows on Effects > Depth of "
                     "Field with the cursor on its row; on page %d%s)", kDofRowName[DofCutGet()], g_pending >= 0 ? g_pending : g_lpage,
                     dofPage ? ", Effects > Depth of Field" : "");
            s_cutWas = cutOff;
        }
    }
    if ((g_pending >= 0 ? g_pending : g_lpage) == LP_FXSETUP && FogRowGet(0) != FOG_OFF) {  // v3.80 E4 (D13); v3.83 EN: the fog rows are on Effects > Environment now (was the Depth of Field page): no live fog in the preview; a paused scene keeps the fog it had
        static int s_fogSaid;
        if (!s_fogSaid)
            s_fogSaid = 1, LogV("fog: the Effects preview draws no fog of its own (a paused scene shows the fog it had when the pause "
                                "began; the shipped picture none): judge the fog in play");
    }
    if (!on || !dev || !FxOnBackBuffer(dev)) {
        if (s_was) s_was = 0, g_dofModeWas = g_dofWhyWas = -1;
        return;
    }
    s_was = 1;
    mode = DofMode(&why);
    if (mode != g_dofModeWas || why != g_dofWhyWas) {
        LogV("depth of field: the Screen Effects preview: %s (%s)", mode == DOFV_SCENE ? "the paused scene with its depth map" :
             mode == DOFV_CARD ? "the backdrop with its own depth" : "no depth of field", kDofWhy[why]);  // v3.61 DF361 (was a sample depth)
        g_dofModeWas = mode, g_dofWhyWas = why;
    }
    if (mode == DOFV_NONE) return;
    DofDevCheck(dev);
    BgPush(BGC_DOF);
    __try {
        FxSurfDesc8 d;
        const int strength = prow - 1;  // v3.71 DF371: the row's (was DofStrGet)
        if (DofCtxSave(dev, &g_dofPv, 3)) {  // DF343-001b: put back below, or by the handler on a fault; v3.47 DF347: c0..c2
            void *const rt = g_dofPv.rt, *const ds = g_dofPv.ds;
            float w, h;
            if (g_dofPv.rsSaved && rt && SUCCEEDED(((FxGetDesc_t)VT(rt, 8))(rt, &d)) && DofBackFmtOk(d.fmt) && d.w >= 64 && d.h >= 64) {  // v3.61 DF361: + 16-bit
                w = (float)d.w, h = (float)d.h;
                if (ds && DofShader(dev)) {
                    DofPlanT pl;  // v3.47 DF347: every code of the strength, marked from the depth map's index
                    DofPlanCodes(strength, &pl);
                    if (mode == DOFV_SCENE && g_dofCapClose) DofPlanFarOnly(&pl, strength);  // v3.52 FX352: as in play
                    // the picture on screen (the pause's own picture, filtered or not, is what the page shows) into the chain
                    ok = DofChainReady(dev, (int)d.w, (int)d.h, d.fmt) &&
                         SUCCEEDED(((FxCopyRects_t)VT(dev, DOFVT_COPYRECTS))(dev, rt, NULL, 0, g_dofFull.surf, NULL)) && DofRunChain(dev, ds);
                    if (mode == DOFV_CARD) {  // the sample depth
                        g_dofCapOk = g_dofBandOk = 0;  // (the scene copy now holds the page's picture)
                        if (ok && !DofRtMake(dev, &g_dofBand, (int)d.w, (int)d.h, 21, "the depth map")) ok = 0;
                        if (ok && DofPicBand(dev, w, h, ds)) {  // v3.61 DF361: the picture's own depth (its bodies sharp)
                            g_dofBandW = (int)d.w, g_dofBandH = (int)d.h;
                        } else if (ok && (!g_dofBandCard || g_dofBandW != (int)d.w || g_dofBandH != (int)d.h)) {
                            ok = DofRtMake(dev, &g_dofBand, (int)d.w, (int)d.h, 21, "the depth map") && DofBandCardDraw(dev, w, h, ds);
                            if (ok) g_dofBandCard = 1, g_dofBandW = (int)d.w, g_dofBandH = (int)d.h;
                        }
                    }
                    if (!DofTargetBack(dev, rt, ds, &g_dofPv.vp)) ok = 0;
                    if (ok) {
                        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_dofPv.sv.vp);
                        DofStArm(&g_dofPv.sv.vp, w, h, -1e9f, 1e9f);  // DF343-001: cleaned on every exit
                        ok = DofDrawSides(dev, &pl, strength, 1, w, h, &draws, NULL, 0.0f, 0.0f, NULL);  // (v3.74 FR374: no radius in the preview)  // (v3.72 DH372: the holes are in the map)  // v3.47 DF347: far, then near (v3.71: no feather, a known limit)
                        if (!DofStDisarm(dev)) ok = 0;
                    }
                } else if (!ds) {
                    static int s_logged;
                    if (!s_logged++) Log("depth of field: the Options frame has no depth-stencil surface: the preview shows no depth of field");
                }
            }
            DofCtxRestoreP(dev, &g_dofPv);
        }
        if (!ok) {
            static volatile LONG s_q;
            if (LogQuota(&s_q, 3)) Log("depth of field: the Screen Effects preview could not draw the depth of field (the page keeps working)");
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_logged;
        if (!s_logged++) LogAnomaly("depth of field", "the Screen Effects preview faulted (logged once)");
        DofCtxRescue(dev, &g_dofPv);  // DF343-001/001b: the saved target, the stencil cleanup, the states
    }
    BgPop();
}

// ---------------------------------------------------------------- install (Init, after ShadowsInstall, before the Options tables)
// the target of the E8 call at va (0 = not a call)
static DWORD DofCallTarget(DWORD va)
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)va;
    return p[0] == 0xE8 ? va + 5 + *(const DWORD *)(p + 1) : 0;
}
static void DofInstall(void)
{
    static const Site kGrid = { 0x4EFBCA, { 0xE8, 0xB1, 0xE1, 0x06, 0x00, 0x85, 0xC0, 0x74, 0x0E }, 9 };  // call 55DD80; test eax,eax; je
    BYTE oldReset[5];
    char buf[32];
    int v;
    DWORD next;
    IniStr("ScreenEffects", "DepthOfField", buf, sizeof buf);
    v = DofParseMode(buf);
    if (v < 0) {
        if (buf[0]) Log("depth of field: [ScreenEffects] DepthOfField=%s is not a value (Off, Cut-scenes, Always): Off", buf);
        v = DOF_OFF;
    }
    g_dofMode = v;
    IniStr("ScreenEffects", "DofStrength", buf, sizeof buf);
    {   // v3.45 QS345: Low / Medium / High; a v3.43 / v3.44 value (no DofStrengthV marker) is migrated once
        int rewrite = 0, mark = 0;
        // v3.45 QS345-02: under the ini fallback (no file could be made; the values may be imported from an older ini) a
        // value reads with the legacy meaning and nothing is written
        const int marker = g_iniFallback ? 0 : GetPrivateProfileIntA("ScreenEffects", "DofStrengthV", 0, g_iniPath);
        v = DofStrMigrate(buf, marker, &rewrite, &mark);
        g_dofStrMarked = marker >= DOF_STR_VER;
        if (g_iniFallback) rewrite = mark = 0;
        if (v < 0) {
            if (buf[0]) Log("depth of field: [ScreenEffects] DofStrength=%s is not a value (Low, Medium, High, Ultra): Medium", buf);  // v3.59 DF359: + Ultra
            v = DOFS_MEDIUM;
        }
        if (rewrite) {
            const BOOL ok = WritePrivateProfileStringA("ScreenEffects", "DofStrength", kDofStrName[v], g_iniPath);
            if (!ok) mark = 0;  // not marked: the next start tries again (a "Medium" written reads as Medium either way)
            Log("depth of field: [ScreenEffects] DofStrength=%s (v3.43 / v3.44) is v3.45's %s (the same look; v3.45 has a new, gentler "
                "Low): %s%s%s", buf, kDofStrName[v], ok ? "written as " : "could not be written to SH4Refined.ini (used for this start)",
                ok ? kDofStrName[v] : "", ok ? " (marker DofStrengthV=" DOF_STR_MARK_S ")" : "");
        }
        if (mark) {
            const BOOL ok = WritePrivateProfileStringA("ScreenEffects", "DofStrengthV", DOF_STR_MARK_S, g_iniPath);
            if (ok) g_dofStrMarked = 1;  // v3.45 QS345-03
            if (!ok || !rewrite)
                Log("depth of field: [ScreenEffects] DofStrength=%s read as %s; the marker DofStrengthV=" DOF_STR_MARK_S " %s", buf,
                    kDofStrName[v], ok ? "was written (once: a later Low stays Low)" : "could not be written");
        }
        {   // v3.59 DF359: a value v3.45 .. v3.58 wrote (marker 345 .. 358): kept as it reads (High = the new, gentler High;
            // Ultra = the old High), the change logged once and the marker raised (a failure: noted again at the next start)
            // (a v3.43 / v3.44 value, mark: the migration above wrote the marker already; under the fallback nothing is written)
            int note = 0;
            const int stale = DofStrNotice(marker, v, buf[0] != 0, &note);
            const int raise = !g_iniFallback && !mark && stale;
            if (g_iniFallback) note = 0;
            if (note)
                Log("depth of field: [ScreenEffects] DofStrength=%s: kept; v3.59's %s is a bit gentler than before (Ultra is v3.58's "
                    "High)", buf, kDofStrName[v]);
            if (raise) {
                const BOOL ok = WritePrivateProfileStringA("ScreenEffects", "DofStrengthV", DOF_STR_MARK_S, g_iniPath);
                if (!ok || note)
                    Log("depth of field: the marker DofStrengthV=%d -> " DOF_STR_MARK_S " %s", marker,
                        ok ? "written (not noted again)" : "could not be written (tried again at the next start)");
            }
        }
    }
    g_dofStr = v;
    {   // v3.71 DF371: In Play / In Cutscenes ([ScreenEffects] DofPlay / DofCutscene). The ini has neither: migrated once from
        // DepthOfField + DofStrength (dof_sim.h DofRowsMigrate; a new install: both Off), written, logged; the old keys stay
        // as written (a rollback to v3.70.1 reads them). One key alone: the other from the old keys too.
        char bp[32], bc[32];
        int p, c, mp, mc, m, s;
        // (read directly, not through kIniKeys / IniStr: that would add a missing key as its default before it is migrated)
        bp[0] = bc[0] = 0;
        if (!g_iniFallback) {
            GetPrivateProfileStringA("ScreenEffects", "DofPlay", "", bp, sizeof bp, g_iniPath);
            GetPrivateProfileStringA("ScreenEffects", "DofCutscene", "", bc, sizeof bc, g_iniPath);
        }
        DofRowsMigrate((int)g_dofMode, (int)g_dofStr, &mp, &mc);
        p = bp[0] ? DofParseRow(bp) : mp, c = bc[0] ? DofParseRow(bc) : mc;
        if (p < 0) Log("depth of field: [ScreenEffects] DofPlay=%s is not a value (Off, Low, Medium, High, Ultra): Off", bp), p = 0;
        if (c < 0) Log("depth of field: [ScreenEffects] DofCutscene=%s is not a value (Off, Low, Medium, High, Ultra): Off", bc), c = 0;
        if (!bp[0] || !bc[0]) {
            const BOOL okP = g_iniFallback || bp[0] || WritePrivateProfileStringA("ScreenEffects", "DofPlay", kDofRowName[p], g_iniPath);
            const BOOL okC = g_iniFallback || bc[0] || WritePrivateProfileStringA("ScreenEffects", "DofCutscene", kDofRowName[c], g_iniPath);
            Log("depth of field: v3.71's rows from DepthOfField %s + DofStrength %s: In Play %s, In Cutscenes %s (%s; the old keys stay "
                "for a rollback and are kept in step)", kDofModeName[(int)g_dofMode], kDofStrName[(int)g_dofStr], kDofRowName[p],
                kDofRowName[c], g_iniFallback ? "the ini fallback: not written" : okP && okC ? "written once" :
                "could not be written to SH4Refined.ini: used for this start, tried again at the next");
        }
        g_dofPlay = p, g_dofCut = c;
        DofRowsLegacy(p, c, (int)g_dofStr, &m, &s);  // the mirror (not written at the start: the keys on disk stay as they are)
        g_dofMode = m, g_dofStr = s;
    }
    g_dofFeather = DofFeatherClamp(GetPrivateProfileIntA("ScreenEffects", "DofFeather", DOF_FEATHER_DEF, g_iniPath));  // v3.71 DF371 (hidden)
    g_dofSpiritKeep = GetPrivateProfileIntA("ScreenEffects", "DofSpirit", 0, g_iniPath) != 0;  // v3.59 DF359 (hidden)
    g_dofCutDemo = GetPrivateProfileIntA("ScreenEffects", "DofCutDemo", 0, g_iniPath) != 0;  // v3.64 DP364 (hidden)
    g_dofDeep = GetPrivateProfileIntA("ScreenEffects", "DofDeepFocus", 1, g_iniPath) != 0;  // v3.70.1 DF3701 (hidden; dof_sim.h)
    g_dofHoles = DofHolesMode(GetPrivateProfileIntA("ScreenEffects", "DofHoles", DOF_HOLES_DEF, g_iniPath));  // v3.72 DH372 (hidden; dof_sim.h DofHolesSharp)
    DofHfReadIni(1);  // v3.72.2 DH3722: DofHoleFill, DofHoleFillRef, DofView (hidden; read again at every Options exit)
    DofHfUnprobedReadIni(1);  // v3.77 DU377: DofHoleFillUnprobed (hidden; read again at every Options exit)
    DofRadReadIni(1);  // v3.74 FR374: DofRadius, DofRadiusInner, DofRadiusOuter (hidden; read again at every Options exit)
    FogReadIni();  // v3.80 E4: [ScreenEffects] Fog, FogDensity, FogColour, FogScatter (kIniKeys: a missing key is added as its default)
    g_dofPrevOn = GetPrivateProfileIntA("ScreenEffects", "DofPreview", 1, g_iniPath) != 0;
    g_dofProbeOn = GetPrivateProfileIntA("ScreenEffects", "DofProbe", 1, g_iniPath) != 0;
    g_dofLogN = GetPrivateProfileIntA("ScreenEffects", "DofLog", 0, g_iniPath) ? 120 : 0;
    g_dofProbeState = g_dofProbeOn ? 0 : 1;
    if (!g_fxOn) {
        Log("depth of field: not available (screen effects not installed: their device helpers); [ScreenEffects] DepthOfField=%s not used",
            kDofModeName[(int)g_dofMode]);
        return;
    }
    next = DofCallTarget(0x402E0D);
    if (!SiteOk(&kGrid) || !next) {
        Log("depth of field: %s is not stock (another mod?): no depth of field ([ScreenEffects] DepthOfField=%s not used)",
            !SiteOk(&kGrid) ? "the render frame's light count call 004EFBCA" : "the device reset call 00402E0D", kDofModeName[(int)g_dofMode]);
        return;
    }
    memcpy(oldReset, (const void *)0x402E0D, 5);
    g_dofResetNext = next;
    if (!PokeBranch(0x402E0D, 0xE8, (const void *)hkDofBeforeReset, 5)) {
        Log("depth of field: 00402E0D could not be written: no depth of field");
        return;
    }
    if (!PokeBranch(0x4EFBCA, 0xE8, (const void *)hkDofGrid, 5)) {
        Poke(0x402E0D, oldReset, 5);  // all or nothing
        Log("depth of field: 004EFBCA could not be written: no depth of field (00402E0D put back%s)",
            memcmp((const void *)0x402E0D, oldReset, 5) ? ": FAILED" : "");
        return;
    }
    g_dofOn = 1;
    DofHfInstall();  // v3.72.2 DH3722: the walls' depth capture (its own byte checks; refused alone, depth of field stays)
    if ((ULONG_PTR)g_dofM & 15u) LogAnomaly("depth of field", "the matrix buffer %p is not 16-byte aligned: 0x55BF50 will fault", (void *)g_dofM);
    Log("depth of field: hooks in place (the render frame before the light grid 004EFBCA; the device reset 00402E0D chained to %08lX); "
        "DepthOfField %s, Strength %s; In Play %s, In Cutscenes %s; depth feather %d; probe %s; preview %s", g_dofResetNext,  // v3.71 DF371: + the rows, the feather
        kDofModeName[(int)g_dofMode], kDofStrName[(int)g_dofStr], kDofRowName[(int)g_dofPlay], kDofRowName[(int)g_dofCut], g_dofFeather,
        g_dofProbeOn ? "on (once per room)" : "off ([ScreenEffects] DofProbe=0)",
        !g_dofPrevOn ? "off ([ScreenEffects] DofPreview=0)" : g_fxPrevHook ? "on (the Screen Effects page, 0x526A53)" : "off (no page backdrop hook)");
    LogV("depth of field: the blur eases in: Low %d far + %d near slices, Medium %d + %d, High %d + %d, Ultra %d + %d (a quarter "
         "level each; Low and Ultra centred on v3.46's steps, Medium and High a bit gentler)", DofRampN(DOFS_LOW, DOF_FAR),
         DofRampN(DOFS_LOW, DOF_NEAR), DofRampN(DOFS_MEDIUM, DOF_FAR), DofRampN(DOFS_MEDIUM, DOF_NEAR), DofRampN(DOFS_HIGH, DOF_FAR),
         DofRampN(DOFS_HIGH, DOF_NEAR), DofRampN(DOFS_ULTRA, DOF_FAR), DofRampN(DOFS_ULTRA, DOF_NEAR));  // v3.47 DF347  // v3.59 DF359: + Ultra
    if (g_dofSpiritKeep)  // v3.59 DF359
        Log("depth of field: [ScreenEffects] DofSpirit=1: the blur is drawn under Spirit Vision too (v3.58's order: its edge world "
            "is built from the blurred frame)");
    if (g_dofFeather != DOF_FEATHER_DEF)  // v3.71 DF371
        Log("depth of field: [ScreenEffects] DofFeather=%d: %s", g_dofFeather, g_dofFeather <= 1 ?
            "v3.70.1's hard steps (each slice one stencil quad at one depth)" : "sub-steps a slice in the depth feather (default 4)");
    if (!g_dofDeep)  // v3.70.1 DF3701
        Log("depth of field: [ScreenEffects] DofDeepFocus=0: v3.70's band rule (the sharp band a fixed ratio of the focus at every "
            "distance; the default widens it for a focus farther than %.0f)", DOF_F_DEEP);
    if (g_dofCutDemo)  // v3.64 DP364
        Log("depth of field: [ScreenEffects] DofCutDemo=1: Cut-scenes blurs the preview on Effects > Depth of Field (v3.62's "
            "demonstration; the default shows no blur for Cut-scenes in any preview)");
}
