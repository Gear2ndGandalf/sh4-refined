// ================================================================ v3.33 CAM333: the over-the-shoulder camera (Option 6 > Camera)
// The user (2026-11-20): "The OTS camera will go into SH4 Refined now ... The switch will sit in Option 6 (Extra Menu)
// and replace 'Save Bank' at the bottom ... Camera will be a menu within Extra Menu and should have all the same
// settings that exist in the Playable Eileen Camera menu." Refined DEFERS to Playable Eileen's camera while that dll
// still has it. Plan and live checklist: staging/v333_feedback/w4_camera/PLAN.md. Pure code: camera_sim.h
// (test/camera_sim_test.c, which also compares it with a transcription of Playable Eileen's code).
//
// A port of Playable Eileen v1.18.2's [Camera] (SH4EileenWeapons.cpp OtsFilter / OtsRay / OtsFovSet / OtsZone*; KB 35,
// 77), itself the cheat table's "Over The Shoulder" v5 (entry 7880). The world camera hands its finished matrix to
// 0x4F7080 (CameraSetNextMatrix: copied to 0xFD5B00, drawn next frame). When that matrix is the rig's normal output
// 0x10843B0 (not a scripted shot 0x1084360, not Room 302's 0x10834D0) and the stage is not 1 (Room 302) or 0x0A, CamFilter
// returns its own matrix: own yaw turned by the look input (right stick 0x1236C54 / 0x1236C58, which the camera keys
// drive; Follow = her facing 0x10A0FC4), rotation 0x4FEEF0(out, pitch, yaw), the eye behind / beside / above the player
// 0x10A0F60 (Height above the feet, whatever the model: Henry or Playable Eileen's Eileen), wall zoom with two rays
// through the camera's own collision query 0x561CD0, the stair spring. Per-30 Hz-tick constants are scaled by the tick
// length ([0x5D5248], as Playable Eileen's RateK / RateExp).
// Sites (GOG v7; byte-checked; listed in SH4WM_Patches through Poke):
//   0x4F7080 `55 8B EC 8B 45 08` (the entry) -> jmp hkCamSet (6 bytes): required; the cheat table's entry 7880 AOBs the
//            same entry (it is saved unticked; with this hook in, its aobscan fails, as with Playable Eileen's)
//   0x50629D `E8 FE 0D FF FF` (the world rig's call 4F70A0, the FOV) -> call hkCamFov: optional ([Camera] Fov)
//   0x4CEA5A `E8 91 59 03 00` / 0x4CEA76 `E8 15 5B 03 00` (the room camera zones' shots 5043F0 / 504590) -> our calls:
//            optional, both or neither ([Camera] FixedCameras)
// The defer rule (camera_sim.h CamDecideOwner): Playable Eileen (dsound.dll, export SH4PE_Patches) patches in its DllMain;
// the order of the two DllMains is the loader's. At this dll's Init: the site already jumps into dsound.dll = Playable
// Eileen owns it; stock with Playable Eileen's patch list filled but without the site = its build has no camera:
// Refined's; stock, its list still empty and its image holding the camera (its log text "byte check failed at 0x4f7080",
// or version 1.18 or older) = wait: nothing is installed, and the first game tick (every DllMain has run) decides again.
// So there are never two hooks, in any load order; the log says who owns the view.
// v3.37 CP337 (USER_FEEDBACK_v3361 item 4, the user's choice "Own pause Camera page"): the settings left Options. Option
// 6's Camera row is the plain OTS / Game switch (CamRow6In); the twelve settings + Back are the pause menu's Extra Menu >
// Camera page (extramenu.inc pm_cam_*), which steps them with CamPauseStep (camera_sim.h CamStepRange / CamStepList) and
// shows these same texts (g_txtCam): one source of truth, one CamWriteKey (saved at once, as before). The Options page
// LP_CAM is gone (its registration, rows and the blue submenu cue). The world is not drawn under the pause (the frozen
// picture), so a change shows the moment play resumes.

#include "camera_sim.h"

static int HasExport(HMODULE mod, const char *name);  // sh4windowmod.c (below)
static DWORD ModuleVersion(HMODULE mod);              // sh4windowmod.c (below)

// ---------------------------------------------------------------- state
static CamCfg g_cam;                    // the clamped settings (game thread)
static float g_camRaw[CAMK_N];          // atof of each key's text (the menu shows these)
static char g_camTxt[CAMK_N][32];       // each key's text as in SH4Refined.ini
static volatile LONG g_camOwner = CAM_OWN_NONE;
static int g_camHooked, g_camFovOn, g_camZoneOn, g_camFault, g_camRechecked;
static CamState g_camSt;
static int g_camHeld;  // v3.88 M: CAMF_* of the last eye (menulive.inc MfCamRefresh: does a wall cut a new Side or Distance short?)
static __declspec(align(16)) float g_camMat[16];   // matrices handed to game code are 16-byte aligned (movaps 0x402030)
static __declspec(align(16)) float g_camSeg[8];    // 0x561CD0 segment: from x y z 1, to x y z 1
static __declspec(align(16)) float g_camPlane[4];  // its plane out: nx ny nz d
static volatile LONG g_camShownTick;               // GetTickCount of the last frame our matrix was shown

// ---------------------------------------------------------------- v3.84 MC: the Mouse Camera ([Camera] MouseCamera, MouseSensitivity)
// The game's own DirectInput mouse (no new device, no raw input, no patch: reads only): gInputMouse 0x5FF268 {mode, flags,
// dx, dy, ...} as InputDI::Poll 0x4074C0 fills it once per main-loop frame (mode 1, the stock value: dx / dy = DIMOUSESTATE2
// lX / lY of this poll, flags bit 1 / 2 set with them). CmPoll (from omni.inc OmniSticks, right after the poll) sums every
// poll; CmFrame (CamFrame, after CamLook) takes the sum, so the turn per count is the same at any frame rate or pacing.
// Without OmniSticks' hook (another mod on 0x5543C0) CmFrame reads this frame's poll itself (one poll per camera frame, as
// the stock loop runs). A bad read or a struct that is not what the decomp says: no mouse turn, one log line.
#include "cammouse_sim.h"
static int InFront(void);                          // sh4windowmod.c (below)
static volatile LONG g_cmOn = 1, g_cmSens = CM_SENS_DEF;  // the rows (defaults On, 6)
static LONG g_cmSnapOn = 1, g_cmSnapSens = CM_SENS_DEF;  // as Options opened
static CamMouseSum g_cmSum;                        // game thread only (OmniSticks and CamFilter run on it)
static int g_cmPollHook;                           // OmniSticks has summed a poll (else CmFrame reads the poll itself)
static int g_cmPlayerCam;                          // v3.84 FIX2: the last frame CamFilter handled was the player camera's (CamFrame shown)
static volatile LONG g_cmFault;                    // a fault reading the mouse: off for the session
static int g_cmTurned, g_cmBadMode, g_cmBadSaid;   // the first-use line; mode not 1; a dropped poll logged
#define CM_MOUSE ((volatile const LONG *)0x5FF268)  // gInputMouse: [0] mode, [1] flags, [2] dx, [3] dy
// One poll's counts: 1 = read (*ok 0 when the flags disagree with the counts), 0 = no reading (fault or mode not 1)
static int CmRead(long *dx, long *dy, int *ok)
{
    LONG mode, flags;
    __try {
        mode = CM_MOUSE[0];
        flags = CM_MOUSE[1];
        *dx = CM_MOUSE[2];
        *dy = CM_MOUSE[3];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_cmFault, 1);
        Log("camera: mouse camera: reading the game's mouse (0x5FF268) faulted (code %08lX): no mouse turn this session", GetExceptionCode());
        return 0;
    }
    if (mode != 1) {  // mode 0 fills dx / dy only while a button is held (decomp dinput_4062b0.cpp:966-989): not ours to read
        if (!g_cmBadMode) {
            g_cmBadMode = 1;
            Log("camera: mouse camera: the game's mouse mode is %ld (1 expected): no mouse turn while it is", (long)mode);
        }
        return 0;
    }
    *ok = ((*dx != 0) == ((flags & 1) != 0)) && ((*dy != 0) == ((flags & 2) != 0));
    return 1;
}
static int CmLive(void)  // v3.84 FIX2: CamMouseLive on the current state (every poll and every camera frame)
{
    return !MfOpen() &&  // v3.86 M1: the mouse is the floating menu's while it is up
           CamMouseLive(g_cmOn != 0, g_cmFault != 0, InFront(), g_cmPlayerCam, GetTickCount() - (DWORD)g_camShownTick);
}
static void CmBypass(void)  // v3.84 FIX2: CamFilter did not run the player camera's frame: the counts so far are discarded
{
    StwNoteEye(NULL, 0.0f, 0.0f, NULL);  // v3.89 W: another camera is shown: nothing opens
    g_cmPlayerCam = 0;
    CamMouseClear(&g_cmSum);
}
static void CmAdd(long dx, long dy, int ok)
{
    if (!CamMousePoll(&g_cmSum, 1, dx, dy, ok) && !g_cmBadSaid) {
        g_cmBadSaid = 1;
        Log("camera: mouse camera: a poll of %ld %ld counts dropped (%s); later drops are counted, not logged", dx, dy,
            ok ? "more than 10000 in one poll" : "the mouse flags disagree with the counts");
    }
}
static void CmPoll(void)  // omni.inc OmniSticks: every game poll, right after it (game thread)
{
    long dx, dy;
    int ok;
    g_cmPollHook = 1;
    if (!g_cmOn || g_cmFault) {  // Off: as v3.83 (no InFront call, no read)
        CamMouseClear(&g_cmSum);
        return;
    }
    if (!CmLive()) {  // v3.84 FIX2: a pause, menu, cut-scene, Room 302, another camera or another window: discarded
        CamMousePoll(&g_cmSum, 0, 0, 0, 1);
        return;
    }
    if (CmRead(&dx, &dy, &ok)) CmAdd(dx, dy, ok);
}
// CamFrame, after CamLook: 1 turned or nothing to do, -1 the angles went non-finite (the caller restarts the camera)
static int CmFrame(CamState *s, int wasInit)
{
    long dx = 0, dy = 0;
    int r;
    if (!g_cmOn || g_cmFault) return 0;
    if (!CmLive()) {  // v3.84 FIX2: the first frame back from a bypass (or behind another window): nothing gathered counts
        CamMouseClear(&g_cmSum);
        return 0;
    }
    if (!g_cmPollHook) {  // no per-poll sum: this frame's poll
        int ok;
        if (CmRead(&dx, &dy, &ok)) CmAdd(dx, dy, ok);
    }
    CamMouseTake(&g_cmSum, &dx, &dy);
    if (!CamMouseGate(1, InFront(), wasInit, GetTickCount() - (DWORD)g_camShownTick)) return 0;  // counts dropped
    r = CamMouse(s, &g_cam, dx, dy, CamMouseK((int)g_cmSens));
    if (r > 0 && !g_cmTurned) {
        g_cmTurned = 1;
        Log("camera: mouse camera: the mouse turns the camera (first %ld %ld counts, Sensitivity %ld = %.3f deg a count%s)", dx, dy,
            (long)g_cmSens, CamMouseK((int)g_cmSens) / CAM_DEG, g_cmPollHook ? "; every poll summed" : "; one poll a frame, OmniSticks' hook not in");
    }
    return r;
}
static HMODULE g_camPe;                            // Playable Eileen's dsound.dll (with SH4PE_Patches), or NULL
static DWORD g_camPeLo, g_camPeHi, g_camUsLo, g_camUsHi;
static DWORD g_camPeVer;
static int g_camPeCode;                            // its image has the camera
typedef struct { DWORD magic, version, count; struct { DWORD va, len; } item[512]; } CamPeList;
static const CamPeList *g_camPeList;
static char g_camPeIni[MAX_PATH];
static volatile LONG g_camPeEnable = 1;            // its [Camera] Enable as last read (its default 1)
static const BYTE kCamStock[6] = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08 };
static const char *const kCamOwnerName[4] = { "nobody (the game's cameras)", "SH4 Refined", "Playable Eileen", "waiting for Playable Eileen" };

// ---------------------------------------------------------------- texts and the rows
#define LP_CAM_PARENT OP_EXTRA             // Option 6 (Extra Menu)  // v3.54 OL34: its origin page (layout.inc moves the row to Controls > Camera)
#define CAM_ROW6 (EM_N + 1)                // its Camera row (was Save Bank)
enum { CAMR_ENABLE, CAMR_DIST, CAMR_SIDE, CAMR_HEIGHT, CAMR_TILT, CAMR_TURN, CAMR_TILTSPD, CAMR_INVX, CAMR_INVY, CAMR_WALL,
       CAMR_MARGIN, CAMR_FIXED, CAMR_N };  // Playable Eileen's Camera folder, in its order; + Back
static const int kCamRowKey[CAMR_N] = { CAMK_ENABLE, CAMK_DISTANCE, CAMK_SIDE, CAMK_HEIGHT, CAMK_TILTDOWN, CAMK_TURNSPEED,
                                        CAMK_TILTSPEED, CAMK_INVERTX, CAMK_INVERTY, CAMK_WALLZOOM, CAMK_WALLMARGIN, CAMK_FIXED };
// v3.55 OL56 (R6, PLAN section 8): the pause Extra Menu > Camera page uses the names of Options > Controls > Camera / Steering
// (ol_words.h, from layout_data.py; were "Tilt down", "Turn speed", "Tilt speed", "Horizontal invert", "Vertical invert",
// "Wall zoom", "Wall margin", "Fixed cameras"), and their lines
static const char *const kCamRowLabel[CAMR_N + 1] = { OLW_CAMERA_CAMERA_MODE_L, OLW_CAMERA_DISTANCE_L, OLW_CAMERA_SIDE_L, OLW_CAMERA_HEIGHT_L,  // v3.64 OL364
                                                      OLW_CAMERA_TILT_DOWN_L, OLW_STEERING_TURN_SPEED_L, OLW_STEERING_TILT_SPEED_L,
                                                      OLW_STEERING_INVERT_TURN_L, OLW_STEERING_INVERT_TILT_L, OLW_STEERING_WALL_ZOOM_L,
                                                      OLW_STEERING_WALL_MARGIN_L, OLW_CAMERA_FIXED_ANGLES_L, OLW_BACK };
// v3.37 CP337: drawn on the pause page now (font 0, centred: at most 480 px, tools\pause_cam_layout.py), four shortened
static const char *const kCamRowDesc[CAMR_N + 1] = {  // v3.55 OL56: the Options rows' lines (each one line of at most 52)
    OLW_CAMERA_CAMERA_MODE_D, OLW_CAMERA_DISTANCE_D, OLW_CAMERA_SIDE_D, OLW_CAMERA_HEIGHT_D, OLW_CAMERA_TILT_DOWN_D,  // v3.64 OL364
    OLW_STEERING_TURN_SPEED_D, OLW_STEERING_TILT_SPEED_D, OLW_STEERING_INVERT_TURN_D, OLW_STEERING_INVERT_TILT_D,
    OLW_STEERING_WALL_ZOOM_D, OLW_STEERING_WALL_MARGIN_D, OLW_CAMERA_FIXED_ANGLES_D,
    "Back to the Submenu." };  // v3.37 CP337: the pause page
// range rows (Playable Eileen's lo / hi / step; 0 = a list row): Left / Right clamp at the ends, Enter steps up and wraps
static const float kCamLo[CAMR_N] = { 0.0f, 0.0f, 0.0f, 150.0f, 0.0f, 0.02f, 0.02f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
static const float kCamHi[CAMR_N] = { 0.0f, 1000.0f, 0.0f, 400.0f, 40.0f, 0.3f, 0.3f, 0.0f, 0.0f, 0.0f, 200.0f, 0.0f };
static const float kCamStep[CAMR_N] = { 0.0f, 25.0f, 0.0f, 10.0f, 1.0f, 0.02f, 0.02f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f };
// list rows (lists wrap; Enable / the switches match on zero / non-zero, as the camera reads them; Side on the number)
#define CAM_OPTMAX 13
static const char *const kCamOptName[CAMR_N][CAM_OPTMAX] = {
    { OLW_CAMERA_CAMERA_MODE_V_GAME, OLW_CAMERA_CAMERA_MODE_V_SHOULDER }, { NULL },  // v3.91 ORDER: as Options  // v3.55 OL56: Shoulder (was "OTS"): the Options word; [Camera] Enable stays 1 / 0  // v3.64 OL364
    { "Left 150", "Left 125", "Left 100", "Left 75", "Left 50", "Left 25", "Centre", "Right 25", "Right 50", "Right 75",
      "Right 100", "Right 125", "Right 150" },
    { NULL }, { NULL }, { NULL }, { NULL }, { "Off", "On" }, { "Off", "On" }, { "Off", "On" }, { NULL }, { "Off", "On" } };  // v3.91 ORDER: Wall Zoom
static const float kCamOptVal[CAMR_N][CAM_OPTMAX] = {
    { 0.0f, 1.0f }, { 0.0f },  // v3.91 ORDER
    { -150.0f, -125.0f, -100.0f, -75.0f, -50.0f, -25.0f, 0.0f, 25.0f, 50.0f, 75.0f, 100.0f, 125.0f, 150.0f },
    { 0.0f }, { 0.0f }, { 0.0f }, { 0.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f }, { 0.0f, 1.0f } };
static const int kCamOptN[CAMR_N] = { 2, 0, 13, 0, 0, 0, 0, 2, 2, 2, 0, 2 };
#define CAM_VMAX 42                        // the most values a row has: Distance / Tilt down, 41 + Custom
// the text block MSG_CAM0.. (sh4windowmod.c): fixed ids first, then the rows' value ids (CamTexts hands them out)
enum { CAMT_ROWL, CAMT_ROWD, CAMT_ROWD_PE, CAMT_ROWD_NA, CAMT_ROWV0, CAMT_TITLE = CAMT_ROWV0 + 4, CAMT_L0,
       CAMT_D0 = CAMT_L0 + CAMR_N + 1, CAMT_VALS = CAMT_D0 + CAMR_N + 1, CAMT_MAX = 256 };
typedef char CamTextsFit[CAMT_MAX <= MSG_PERF0 - MSG_CAM0 ? 1 : -1];  // v3.37 MERGE: the block ends at MSG_PERF0
static BYTE g_txtCam[CAMT_MAX][64];  // v3.37 CP337: 64 (the Camera row's longer description)
#define CAM_TXT ((size_t)sizeof g_txtCam[0])
static DWORD g_camIds[CAMR_N][CAM_VMAX], g_camRowIds[4];
static int g_camN[CAMR_N];                 // values of each row (lists: options; ranges: grid points) + 1 Custom (Side, ranges)
static int g_camIdx[CAMR_N];               // each row's value now (g_camN[r] = Custom)
static int g_camCust[CAMR_N];              // the text index of each row's Custom value (-1 none)
static char g_camSnap[CAMR_N][32];         // the rows' texts as Options opened

static const BYTE *CamText(int id)
{
    const int i = id - MSG_CAM0;
    return i >= 0 && i < CAMT_MAX ? g_txtCam[i] : g_txtCam[CAMT_ROWL];
}
static int CamIsRange(int r) { return kCamStep[r] > 0.0f; }
static int CamGridN(int r) { return CamIsRange(r) ? (int)((kCamHi[r] - kCamLo[r]) / kCamStep[r] + 0.5f) + 1 : kCamOptN[r]; }
static int CamHasCustom(int r) { return CamIsRange(r) || r == CAMR_SIDE; }
static void CamFmt(char *out, size_t n, float v)
{
    sprintf_s(out, n, "%g", v);
    if (!strcmp(out, "-0")) strcpy_s(out, n, "0");
}

static void CamTexts(void)
{
    // v3.53 OL1: Option 6's row (the pause page keeps its own words until R6): OTS -> Shoulder; "Playable Eileen" (15
    // characters, it moved the value column) -> Eileen; the ini keeps [Camera] Enable 1 / 0
    static const char *const kRowV[4] = { OLW_CAMERA_CAMERA_MODE_V_SHOULDER, OLW_CAMERA_CAMERA_MODE_V_GAME, OLW_CAM_V_PE, OLW_CAM_V_NA };  // v3.64 OL364
    int r, v, t = CAMT_VALS;
    Encode(g_txtCam[CAMT_ROWL], CAM_TXT, OLW_CAMERA_CAMERA_MODE_L);  // v3.64 OL364
    Encode(g_txtCam[CAMT_ROWD], CAM_TXT, OLW_CAMERA_CAMERA_MODE_D);  // v3.37 CP337  // v3.53 OL1: (CamRow6Desc: a line per value + where the settings are)  // v3.64 OL364
    Encode(g_txtCam[CAMT_ROWD_PE], CAM_TXT, OLW_CAM_PE);  // v3.53 OL1
    Encode(g_txtCam[CAMT_ROWD_NA], CAM_TXT, OLW_NA_GAME);
    for (v = 0; v < 4; ++v) {
        Encode(g_txtCam[CAMT_ROWV0 + v], CAM_TXT, kRowV[v]);
        g_camRowIds[v] = MSG_CAM0 + CAMT_ROWV0 + v;
    }
    Encode(g_txtCam[CAMT_TITLE], CAM_TXT, "Camera Settings");  // v3.119.0 (was Camera)  // v3.37 CP337: the pause page's header
    for (r = 0; r <= CAMR_N; ++r) {
        Encode(g_txtCam[CAMT_L0 + r], CAM_TXT, kCamRowLabel[r]);
        Encode(g_txtCam[CAMT_D0 + r], CAM_TXT, kCamRowDesc[r]);
    }
    for (r = 0; r < CAMR_N; ++r) {
        const int n = CamGridN(r);
        g_camN[r] = n;
        g_camCust[r] = -1;
        for (v = 0; v < n && v < CAM_VMAX - 1 && t < CAMT_MAX; ++v, ++t) {
            char s[24];
            if (CamIsRange(r)) CamFmt(s, sizeof s, kCamLo[r] + (float)v * kCamStep[r]);
            else strcpy_s(s, sizeof s, kCamOptName[r][v]);
            Encode(g_txtCam[t], CAM_TXT, s);
            g_camIds[r][v] = MSG_CAM0 + t;
        }
        if (CamHasCustom(r) && t < CAMT_MAX) {
            g_camCust[r] = t;
            Encode(g_txtCam[t], CAM_TXT, "Custom");
            g_camIds[r][n] = MSG_CAM0 + t++;
        }
    }
    if (t > CAMT_MAX - 1) Log("camera: the text block is full (%d of %d)", t, CAMT_MAX);  // (cannot happen: 224 used)
}

// Each row's value index from the key's number now; a Custom value shows its number (ranges) or "Custom" (Side).
static void CamRefreshRows(void)
{
    int r;
    for (r = 0; r < CAMR_N; ++r) {
        const float raw = g_camRaw[kCamRowKey[r]];
        const int n = g_camN[r];
        int idx = n;
        if (CamIsRange(r)) {
            const float tt = (raw - kCamLo[r]) / kCamStep[r];
            const float k = floorf(tt + 0.5f);
            if (fabsf(tt - k) < 1e-3f && k >= 0.0f && k < (float)n) idx = (int)k;
        } else if (r == CAMR_SIDE) {
            int o;
            for (o = 0; o < n; ++o)
                if (fabsf(raw - kCamOptVal[r][o]) < 0.01f) idx = o;
        } else {
            int o;
            for (o = n - 1; o > 0 && (kCamOptVal[r][o] != 0.0f) != (raw != 0.0f); --o) {}
            idx = o;
        }
        if (idx >= n && g_camCust[r] >= 0) {
            char s[24];
            if (CamIsRange(r)) CamFmt(s, sizeof s, raw);
            else strcpy_s(s, sizeof s, "Custom");
            Encode(g_txtCam[g_camCust[r]], CAM_TXT, s);
        }
        if (idx >= n && g_camCust[r] < 0) idx = 0;
        g_camIdx[r] = idx;
    }
}

// The texts read: clamp as Playable Eileen does, log a change, restart behind the player when it was just turned on
static int g_camQuiet;  // v3.86 M3: a dial of the floating menu is being dragged: applied, not logged step by step
static void CamApply(const char *why)
{
    CamCfg c;
    int k;
    for (k = 0; k < CAMK_N; ++k) g_camRaw[k] = (float)atof(g_camTxt[k]);
    CamCfgFrom(g_camRaw, &c);
    c.see = g_cam.see, c.seeSeq = g_cam.seeSeq;  // v3.89 W: not one of these keys
    if (memcmp(&c, &g_cam, sizeof c)) {
        if (c.on && !g_cam.on) g_camSt.init = 0;  // switched on: start behind the player
        g_cam = c;
        if (!g_camQuiet) Log("camera: %s (%s): distance %g side %g height %g tilt %g, smoothing %g, turn %g tilt %g speed, invert %d %d, "
            "follow %d, wall zoom %d (margin %g, out %g, in %g, ceiling %g), stairs %g, fov %g, fixed cameras %s",
            c.on ? "over the shoulder" : "the game's", why, c.dist, c.side, c.height, c.tiltDeg, c.smooth, c.turnSpeed,
            c.tiltSpeed, c.invX, c.invY, c.follow, c.wall, c.margin, c.zoomOut, c.zoomIn, c.ceil, c.hSmooth, c.fov,
            c.fixedCams ? "the game's" : "off");
    }
    CamRefreshRows();
}

// v3.64 OC364: hidden [Camera] OpenAir (not written to the ini, not in the menu, not imported from Playable Eileen):
// 1 (default; missing or anything but 0) = in the Water Prison's outside (stage 4 room 0x1F) the eye passes the
// walkway's invisible edge wall (camera_sim.h CamOpenAirPass); 0 = the walls hold it there as everywhere (v3.63.3).
static volatile LONG g_camOpenAir = 1;
static void CamReadOpenAir(int atInit)
{
    char buf[16];
    LONG on = 1;
    if (!g_iniFallback && GetPrivateProfileStringA("Camera", "OpenAir", "", buf, sizeof buf, g_iniPath) && atoi(buf) == 0 &&
        buf[0] == '0')
        on = 0;
    if (atInit || on != g_camOpenAir)
        LogV("camera: [Camera] OpenAir %ld (hidden): %s", on, on ? "the Water Prison's outside (4:1F): the eye passes the walkway's "
             "invisible edge wall into the open air (only the edge's own planes; the tower, stairs, railings, floors and "
             "CeilingLimit still hold it)"  // v3.64 FIX1 OC364-001
             : "off: walls hold the eye there as in every room (v3.63.3)");
    InterlockedExchange(&g_camOpenAir, on);
}

// v3.77.1 PIT: hidden [Camera] PitPass (not written to the ini, not in the menu, not imported from Playable Eileen):
// 1 (default; missing or anything but 0) = in the Wall Boss room (stage 0x0B room 7) the eye passes the pit's invisible
// block (its four faces; camera_sim.h CamPitFace / CamPitRule: the ray is cast again from where it leaves the block, so the
// outer walls still hold the eye); 0 = as v3.77.0.
static volatile LONG g_camPitPass = 1;
static void CamReadPitPass(int atInit)
{
    char buf[16];
    LONG on = 1;
    if (!g_iniFallback && GetPrivateProfileStringA("Camera", "PitPass", "", buf, sizeof buf, g_iniPath) && atoi(buf) == 0 &&
        buf[0] == '0')
        on = 0;
    if (atInit || on != g_camPitPass)
        LogV("camera: [Camera] PitPass %ld (hidden): %s", on, on ? "the Wall Boss room (11:7): the eye passes the pit's invisible block "
             "(x -481 .. 638, z -632 .. 1594) and is cast again from where it leaves it; the outer walls, floors and CeilingLimit still hold it"
             : "off: the block holds the eye there as in v3.77.0");
    InterlockedExchange(&g_camPitPass, on);
}

// v3.84 MC: [Camera] MouseCamera (Off / On, default On) and MouseSensitivity (1..20, default 6): new keys, so a missing key
// is added with its default (IniStr) and every player gets On. Not part of Playable Eileen's import (it walks kCamKey only).
static const char *const kCmOnName[2] = { "Off", "On" };
static void CmReadIni(int atInit)
{
    char b[32];
    int known, v;
    if (atInit) IniStr("Camera", "MouseCamera", b, sizeof b);
    else if (g_iniFallback) return;
    else GetPrivateProfileStringA("Camera", "MouseCamera", kCmOnName[g_cmOn ? 1 : 0], b, sizeof b, g_iniPath);
    v = CamMouseOnOfText(b, &known);
    if (!known) Log("camera: [Camera] MouseCamera=%s is not Off or On: On", b);
    if (v != (int)g_cmOn) {
        if (!atInit) LogV("camera: [Camera] MouseCamera read again: %s", kCmOnName[v]);
        if (!atInit && g_snapOn) g_cmSnapOn = v;  // an edit outside the game: "No" at the exit does not undo it
        InterlockedExchange(&g_cmOn, v);
    }
    if (atInit) IniStr("Camera", "MouseSensitivity", b, sizeof b);
    else {
        char d[8];
        sprintf_s(d, sizeof d, "%ld", (long)g_cmSens);
        GetPrivateProfileStringA("Camera", "MouseSensitivity", d, b, sizeof b, g_iniPath);
    }
    v = CamMouseSensOfText(b, &known);
    if (!known) Log("camera: [Camera] MouseSensitivity=%s is not 1 to 20: 6", b);
    if (v != (int)g_cmSens) {
        if (!atInit) LogV("camera: [Camera] MouseSensitivity read again: %d", v);
        if (!atInit && g_snapOn) g_cmSnapSens = v;
        InterlockedExchange(&g_cmSens, v);
    }
    if (atInit)
        Log("camera: mouse camera %s, Sensitivity %ld (%.3f deg a count; the game's DirectInput mouse 0x5FF270 / 0x5FF274, summed per poll)",
            kCmOnName[g_cmOn ? 1 : 0], (long)g_cmSens, CamMouseK((int)g_cmSens) / CAM_DEG);
}

// [Camera] of SH4Refined.ini: at Init through IniStr (a missing key is added with its default); later straight reads
// (an edit outside the game: the Options snapshot follows it, so "No" at the exit never undoes it, as [Gameplay])
static void CamReadIni(int atInit)
{
    int k, outside = 0;
    for (k = 0; k < CAMK_N; ++k) {
        char buf[32];
        if (atInit) {
            IniStr("Camera", kCamKey[k], buf, sizeof buf);
        } else {
            if (g_iniFallback) return;
            GetPrivateProfileStringA("Camera", kCamKey[k], g_camTxt[k], buf, sizeof buf, g_iniPath);
            if (strcmp(buf, g_camTxt[k])) {
                int r;
                ++outside;
                for (r = 0; r < CAMR_N; ++r)
                    if (kCamRowKey[r] == k && g_snapOn) strcpy_s(g_camSnap[r], sizeof g_camSnap[r], buf);
                LogV("camera: [Camera] %s read again: %s (was %s)", kCamKey[k], buf, g_camTxt[k]);
            }
        }
        strcpy_s(g_camTxt[k], sizeof g_camTxt[k], buf);
    }
    if (atInit || outside) CamApply(atInit ? "SH4Refined.ini" : "SH4Refined.ini edited");
    CamReadOpenAir(atInit);  // v3.64 OC364
    CamReadPitPass(atInit);  // v3.77.1 PIT
    CmReadIni(atInit);       // v3.84 MC
    StwReadIni(atInit);       // v3.89 W: SeeThrough (walls.inc)
}

// One key from the menu: saved at once (the value applies at once either way)
static void CamWriteKey(int k, const char *text)
{
    char was[32];
    if (k < 0 || k >= CAMK_N || !strcmp(g_camTxt[k], text)) return;
    strcpy_s(was, sizeof was, g_camTxt[k]);
    strcpy_s(g_camTxt[k], sizeof g_camTxt[k], text);
    if (!g_iniFallback && !WritePrivateProfileStringA("Camera", kCamKey[k], text, g_iniPath))
        Log("camera: [Camera] %s=%s applies now but could not be saved in SH4Refined.ini (error %lu)", kCamKey[k], text, GetLastError());
    else
        Log("camera: [Camera] %s=%s (was %s)", kCamKey[k], text, was);
    CamApply("menu");
}
// v3.86 M3: the floating menu's rows. save 0 = live only (a dial being dragged): the file stays as it is, no line in the log; save 1 = the
// key is written EVEN IF the text is unchanged (it is, after the last live step). The ini poll waits while the menu holds a live value
// (v3.88 M: MfEditPending), so it stays until it is saved (CamReadIni).
static void CamMenuKey(int k, const char *text, int save)
{
    if (k < 0 || k >= CAMK_N) return;
    if (strcmp(g_camTxt[k], text)) {
        strcpy_s(g_camTxt[k], sizeof g_camTxt[k], text);
        g_camQuiet = !save;
        CamApply("floating menu");
        g_camQuiet = 0;
    }
    if (!save) return;
    if (!g_iniFallback && !WritePrivateProfileStringA("Camera", kCamKey[k], text, g_iniPath))
        Log("camera: [Camera] %s=%s applies now but could not be saved in SH4Refined.ini (error %lu)", kCamKey[k], text, GetLastError());
    else
        Log("camera: [Camera] %s=%s (floating menu)", kCamKey[k], text);
}

// Playable Eileen's [Camera] into SH4Refined.ini: once at the first start of this version (the user's settings), and
// again whenever they change while its camera owns the view (so the takeover starts from the latest). Returns the keys written.
static int CamImportPe(const char *why)
{
    char sec[64], list[512];
    int k, n = 0, len = 0;
    if (g_iniFallback || GetPrivateProfileSectionA("Camera", sec, sizeof sec, g_camPeIni) == 0) return 0;
    list[0] = 0;
    for (k = 0; k < CAMK_N; ++k) {
        char v[32], cur[32];
        GetPrivateProfileStringA("Camera", kCamKey[k], "\x01", v, sizeof v, g_camPeIni);
        if (!strcmp(v, "\x01")) continue;  // missing there: ours stays
        GetPrivateProfileStringA("Camera", kCamKey[k], "\x01", cur, sizeof cur, g_iniPath);
        if (!strcmp(v, cur)) continue;
        if (!WritePrivateProfileStringA("Camera", kCamKey[k], v, g_iniPath)) continue;
        ++n;
        if (len < (int)sizeof list - 40) len += sprintf_s(list + len, sizeof list - len, "%s%s %s", n > 1 ? ", " : "", kCamKey[k], v);
    }
    if (n) Log("camera: [Camera] %s from SH4PlayableEileen.ini: %d key(s): %s", why, n, list);
    return n;
}

// ---------------------------------------------------------------- Playable Eileen and the hook site
static void CamModRange(HMODULE m, DWORD *lo, DWORD *hi)
{
    const BYTE *b = (const BYTE *)m;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(b + ((const IMAGE_DOS_HEADER *)b)->e_lfanew);
    *lo = (DWORD)(ULONG_PTR)b;
    *hi = *lo + nt->OptionalHeader.SizeOfImage;
}
// Its image holds the camera: the log text of its 004F7080 byte check (every build since v0.84 has it)
static int CamImageHas(HMODULE m, const char *needle)
{
    const BYTE *b = (const BYTE *)m;
    const size_t nl = strlen(needle);
    int found = 0;
    __try {
        const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(b + ((const IMAGE_DOS_HEADER *)b)->e_lfanew);
        const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
        WORD i;
        for (i = 0; i < nt->FileHeader.NumberOfSections && !found; ++i, ++s) {
            const BYTE *p = b + s->VirtualAddress;
            DWORD n = s->Misc.VirtualSize < s->SizeOfRawData || !s->SizeOfRawData ? s->Misc.VirtualSize : s->SizeOfRawData, j;
            if (!(s->Characteristics & IMAGE_SCN_MEM_READ) || (s->Characteristics & IMAGE_SCN_MEM_DISCARDABLE) || n < nl) continue;
            for (j = 0; j + nl <= n; ++j)
                if (p[j] == (BYTE)needle[0] && !memcmp(p + j, needle, nl)) {
                    found = 1;
                    break;
                }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        found = 0;
    }
    return found;
}
static void CamProbePe(void)
{
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    g_camPe = NULL;
    g_camPeList = NULL;
    if (!ds || !HasExport(ds, "SH4PE_Patches")) return;
    g_camPe = ds;
    CamModRange(ds, &g_camPeLo, &g_camPeHi);
    g_camPeVer = ModuleVersion(ds);
    g_camPeList = (const CamPeList *)GetProcAddress(ds, "SH4PE_Patches");
    if (g_camPeList && g_camPeList->magic != 0x45504853) g_camPeList = NULL;
    g_camPeCode = CamImageHas(ds, "byte check failed at 0x4f7080") || (g_camPeVer && g_camPeVer <= 0x00010012);
}
static int CamPeRan(void) { return g_camPeList && g_camPeList->count > 0; }
// v3.34 PEC334: a game function SH4 Refined only CALLS (never patches) that Playable Eileen has hooked: a jmp into its
// dsound.dll at the entry, the entry inside a range of its SH4PE_Patches list. PE's hooks there keep the function's
// contract (0x5736D0 resolves its live pack's keys and passes the rest on, 0x553AA0 guards her animation slots,
// 0x4F55E0 answers the Eileen-weapon class), so calls through them are fine. v3.33 refused such a site when PE's dll had
// patched before SH4 Refined's start (a start-up order race), which left the Extra Menu, Supply Drops and the Eileen
// outfit out for the session. `who` names the feature for the one log line.
static int PeHookedCallee(DWORD va, const char *who)
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)va;
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    const CamPeList *L;
    DWORD lo = 0, hi = 0, to, i, n;
    if (!ds || p[0] != 0xE9 || !HasExport(ds, "SH4PE_Patches")) return 0;
    CamModRange(ds, &lo, &hi);
    to = va + 5 + *(const DWORD *)(p + 1);
    if (to < lo || to >= hi) return 0;
    L = (const CamPeList *)GetProcAddress(ds, "SH4PE_Patches");
    if (!L || L->magic != 0x45504853) return 0;
    n = L->count > 512 ? 512 : L->count;
    for (i = 0; i < n; ++i)
        if (L->item[i].va <= va && va < L->item[i].va + L->item[i].len) {
            Log("%s: %08lX is hooked by Playable Eileen (a jmp into its dsound.dll, listed in its patches): SH4 Refined calls "
                "it through PE's hook", who, va);
            LhSiteForgive(va);  // v3.35 W0: not a failed byte check in the start-up summary
            return 1;
        }
    return 0;
}
static int CamPeListsSite(void)
{
    DWORD i, n;
    if (!g_camPeList) return 0;
    n = g_camPeList->count;
    if (n > 512) n = 512;
    for (i = 0; i < n; ++i)
        if (g_camPeList->item[i].va <= 0x4F7080 && 0x4F7080 < g_camPeList->item[i].va + g_camPeList->item[i].len) return 1;
    return 0;
}
static int CamSiteState(BYTE *b6)
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)0x4F7080;
    DWORD to;
    memcpy(b6, p, 6);
    if (!memcmp(b6, kCamStock, 6)) return CAMS_STOCK;
    if (b6[0] != 0xE9) return CAMS_OTHER;
    to = 0x4F7085 + *(const DWORD *)(b6 + 1);
    if (g_camPe && to >= g_camPeLo && to < g_camPeHi) return CAMS_JMP_PE;
    if (to >= g_camUsLo && to < g_camUsHi) return CAMS_JMP_US;
    return CAMS_JMP_OTHER;
}
static const char *CamHex6(const BYTE *b)
{
    static char s[24];
    sprintf_s(s, sizeof s, "%02X %02X %02X %02X %02X %02X", b[0], b[1], b[2], b[3], b[4], b[5]);
    return s;
}
static void CamReadPeEnable(void)
{
    char v[32];
    if (!g_camPeIni[0]) return;
    GetPrivateProfileStringA("Camera", "Enable", "1", v, sizeof v, g_camPeIni);
    InterlockedExchange(&g_camPeEnable, atof(v) != 0.0);
}

// ---------------------------------------------------------------- the camera (game thread)
// v3.64 OC364: ctx = CamOaCtx (open air: on in the Water Prison's outside with OpenAir 1; the player; rays let through)
// v3.77.1 PIT: pitOn = the Wall Boss room with PitPass 1 and the player outside the block; pitPassed / pitHeld = rays freed /
// kept by camera_sim.h CamPitRule this frame
typedef struct { int on; const float *pos; int passed; int pitOn, pitPassed, pitHeld; } CamOaCtx;
static int CamGameQuery(void *ctx, const float *seg, float *plane)  // the game's 0x561CD0 as a CamRayFn
{
    int r;
    (void)ctx;
    memcpy(g_camSeg, seg, sizeof g_camSeg);
    r = ((int(__cdecl *)(float *, float *))0x561CD0)(g_camSeg, g_camPlane);
    memcpy(plane, g_camPlane, sizeof g_camPlane);
    return r;
}
static int CamRayGame(void *ctx, const float *seg, float *plane)
{
    CamOaCtx *const oa = (CamOaCtx *)ctx;
    int r;
    r = CamGameQuery(NULL, seg, plane);
    if (r && oa && oa->pitOn) {  // v3.77.1 PIT: the pit's invisible block: pass its face and cast again from where the ray leaves it
        int how;
        r = CamPitRule(CamGameQuery, NULL, seg, r, plane, &how);
        if (how == CAMP_HOLD) ++oa->pitHeld;
        else if (how != CAMP_NONE) ++oa->pitPassed;
        return r;
    }
    if (r && oa && oa->on && CamOpenAirPass(oa->pos, g_camSeg, g_camPlane)) {  // v3.64 OC364: the invisible edge: no wall
        ++oa->passed;
        return 0;
    }
    return r;
}
enum { CAMM_OTS, CAMM_FP, CAMM_OFF, CAMM_R302, CAMM_OTHER, CAMM_RESET };
static void CamMode(int mode, const void *m, DWORD stage)
{
    static int s_mode = -1;
    static volatile LONG s_q;
    static const char *const kWhat[6] = { "over the shoulder", "first person (a wall is too close)", "the game's (Camera Game)",
                                          "the game's (Room 302)", "the game's (a scripted shot or another camera)",
                                          "the game's for one frame (restarting behind the player)" };
    if (mode == s_mode) return;
    s_mode = mode;
    if (LogQuota(&s_q, 300)) LogV("camera: view %s (stage %lu, matrix %p)", kWhat[mode], stage, m);
}
static const CamCfg *PaPCam(const CamCfg *c, float *lift);  // v3.102.0 PLAYAS: playas_page.inc: Distance and Height for a played being; else c itself. v3.104.0 PLAYASFIX: + how high above Henry's floor it is
static const float *CamFrame(const float *m, DWORD stage)
{
    const CamCfg *cfg;  // v3.102.0 PLAYAS
    static int s_wall, s_stair;
    static volatile LONG s_qw, s_qs, s_qa;
    CamState *const s = &g_camSt;
    const int wasInit = g_camSt.init;  // v3.84 MC: the mouse turns only a camera that was already running
    const float *pos = (const float *)0x10A0F60;
    const float facing = *(volatile const float *)0x10A0FC4;
    const float rk = CamRateK(*(volatile const int *)0x5D5248);
    const float lx = *(volatile const float *)0x1236C54, ly = *(volatile const float *)0x1236C58;
    const unsigned coll = *(volatile const unsigned *)0x12F6D70;
    float hy, lag;
    float lift = 0.0f, up[3];  // v3.104.0 PLAYASFIX (F5)
    int flags = 0;
    CamOaCtx oa;  // v3.64 OC364
    static unsigned s_oaColl;
    static int s_oaSaid;
    static volatile LONG s_qo, s_qp;
    static unsigned s_pitColl;
    static int s_pitSaid;
    static unsigned s_pitRays, s_pitHeld, s_pitFrames;
    oa.on = g_camOpenAir && CamOpenAirRoom(stage, *(volatile const DWORD *)0xFD5A94);  // 0xFD5A94: the room number
    oa.pos = pos;
    oa.passed = 0;
    oa.pitOn = g_camPitPass && CamPitRoom(stage, *(volatile const DWORD *)0xFD5A94) && !CamPitIn(pos[0], pos[2]);  // v3.77.1 PIT: (the player in the block, which should never happen: off)
    oa.pitPassed = oa.pitHeld = 0;
    if (!CamLook(s, &g_cam, facing, lx, ly, rk)) {
        if (LogQuota(&s_qa, 20))
            LogAnomaly("camera", "non-finite angles (facing %g, look %g %g, yaw %g pitch %g): restarted behind the player",
                       facing, lx, ly, s->yaw, s->pitch);
        CamMode(CAMM_RESET, m, stage);
        CmBypass();  // v3.84 FIX2: the game's matrix shown this frame
        return m;
    }
    if (CmFrame(s, wasInit) < 0) {  // v3.84 MC: the mouse's turn (Off: nothing)
        if (LogQuota(&s_qa, 20)) LogAnomaly("camera", "non-finite angles after the mouse turn: restarted behind the player");
        CamMode(CAMM_RESET, m, stage);
        CmBypass();  // v3.84 FIX2: the game's matrix shown this frame
        return m;
    }
    ((void(__cdecl *)(float *, float, float))0x4FEEF0)(g_camMat, s->curP, s->cur);
    hy = CamHeight(s, &g_cam, pos, coll, rk);
    g_cam.see = StwCamMode();  // v3.89 W: 0 unless the opening is known to work
    cfg = PaPCam(&g_cam, &lift);  // v3.102.0 PLAYAS
    up[0] = pos[0], up[1] = pos[1] - lift, up[2] = pos[2];  // v3.104.0 PLAYASFIX (F5): a being that flies or climbs: the same view, that much higher (0 = as ever)
    if (!CamEye(s, cfg, g_camMat, g_camMat + 8, up, hy - lift, coll, *(volatile const DWORD *)0x12F6D74 != 0, rk, CamRayGame, &oa,
                g_camMat + 12, &flags)) {
        if (LogQuota(&s_qa, 20))
            LogAnomaly("camera", "non-finite eye (player %g %g %g, height %g, distance %g side %g): the game's camera this frame",
                       pos[0], pos[1], pos[2], hy, g_cam.dist, g_cam.side);
        CamMode(CAMM_RESET, m, stage);
        CmBypass();  // v3.84 FIX2: the game's matrix shown this frame
        return m;
    }
    g_camHeld = flags;  // v3.88 M
    {   // rate-limited notes for a tester: the wall zoom and the stair spring engaging
        const int wall = (flags & CAMF_WALL) != 0;
        if (wall != s_wall) {
            s_wall = wall;
            if (wall && LogQuota(&s_qw, 100))  // v3.64 OC364: + which limit (the CeilingLimit holds it too: same flag)
                LogV("camera: wall zoom: a wall holds the eye at %.0f of %.0f (margin %.0f)%s%s", s->curB, g_cam.dist, g_cam.margin,
                     flags & CAMF_FP ? ", first person" : "",
                     flags & CAMF_CEIL ? " (the CeilingLimit, not a wall: the eye at most that high above the feet)" : "");
            else if (!wall)
                LogT("camera: wall zoom released");
        }
        lag = hy - pos[1];
        if (!s_stair && fabsf(lag) > 20.0f) {
            s_stair = 1;
            if (LogQuota(&s_qs, 100)) LogV("camera: stair smoothing: the view trails the player's height by %.0f (StairSmoothing %g)", lag, g_cam.hSmooth);
        } else if (s_stair && fabsf(lag) < 2.0f) {
            s_stair = 0;
            LogT("camera: stair smoothing caught up");
        }
    }
    if (coll != s_oaColl) s_oaColl = coll, s_oaSaid = 0;  // v3.64 OC364: once a room visit (a new collision file)
    if (oa.passed && !s_oaSaid) {
        s_oaSaid = 1;
        if (LogQuota(&s_qo, 50))
            LogV("camera: open air: stage %lu room %lX (the Water Prison's outside): the eye passes the walkway's invisible edge "
                 "wall (its own planes, %.0f u from the tower's axis; the player %.0f u) into the open air ([Camera] OpenAir 1)",
                 stage, *(volatile const DWORD *)0xFD5A94 & 0xFFFF, 2552.1,  // v3.64 FIX1 OC364-001: the edge's planes (was CAM_OA_EDGE)
                 sqrtf((pos[0] - CAM_OA_CX) * (pos[0] - CAM_OA_CX) + (pos[2] - CAM_OA_CZ) * (pos[2] - CAM_OA_CZ)));
    }
    // v3.77.1 PIT: once a room visit (a new collision file) the first pass is logged, and the visit's totals when it ends
    if (coll != s_pitColl) {
        if (s_pitRays && LogQuota(&s_qp, 60))
            LogV("camera: pit pass: the visit ended: %u ray(s) passed the pit's block in %u frame(s), %u kept by it", s_pitRays,
                 s_pitFrames, s_pitHeld);
        s_pitColl = coll, s_pitSaid = 0, s_pitRays = s_pitFrames = s_pitHeld = 0;
    }
    if (oa.pitPassed || oa.pitHeld) {
        s_pitRays += (unsigned)oa.pitPassed;
        s_pitHeld += (unsigned)oa.pitHeld;
        if (oa.pitPassed) ++s_pitFrames;
    }
    if (oa.pitPassed && !s_pitSaid) {
        s_pitSaid = 1;
        if (LogQuota(&s_qp, 60))
            LogV("camera: pit pass: stage %lu room %lX (the Wall Boss room): the eye passes the pit's invisible block (the ray is "
                 "cast again from where it leaves it; the player %.0f %.0f) ([Camera] PitPass 1)",
                 stage, *(volatile const DWORD *)0xFD5A94 & 0xFFFF, pos[0], pos[2]);
    }
    CamMode(flags & CAMF_FP ? CAMM_FP : CAMM_OTS, m, stage);
    StwNoteEye(flags & CAMF_FP ? NULL : g_camMat + 12, s->curB, s->stwWall, s->stwPlane);  // v3.89 W  // v3.91 WALLS: + the first wall on its way
    InterlockedExchange(&g_camShownTick, (LONG)GetTickCount());
    g_cmPlayerCam = 1;  // v3.84 FIX2: the player camera's frame is shown: the mouse counts are live again from the next poll
    return g_camMat;
}
static void CamHeldLog(int held)  // v3.88 M: menulive.inc: a wall cuts the Side (CAMF_SIDE) or the Distance (CAMF_BOOM) chosen in the floating menu short
{
    if (held & CAMF_SIDE) Log("camera: a wall holds the side at %.0f of %.0f (chosen in the floating menu)", g_camSt.roomS, fabsf(g_cam.side));
    if (held & CAMF_BOOM) Log("camera: a wall holds the eye at %.0f of %.0f from the shoulder (Distance %.0f, chosen in the floating menu)", g_camSt.roomB, g_camSt.wantB, g_cam.dist);
}
// Called at the entry of 0x4F7080 with the matrix to show next frame; returns the matrix to show instead.
static const float *g_camLastM;  // v3.87 M2: the matrix of the last 0x4F7080 (menulive.inc MfCamRefresh: only the player rig's is shown again)
static float g_camLastFov;  // v3.87 M2: ... and the rig's last angle
static const float *__cdecl CamFilter(const float *m)
{
    const DWORD stage = *(volatile const DWORD *)0xFD5A90;
    const float *r = m;
    g_camLastM = m;  // v3.87 M2
    if (!g_camHooked || g_camFault) return m;
    if (!g_cam.on) {
        CmBypass();  // v3.84 FIX2
        CamMode(CAMM_OFF, m, stage);
        return m;
    }
    if (m != (const float *)0x10843B0) {
        CmBypass();  // v3.84 FIX2: another camera (a cut-scene, a scripted view): its counts never reach the player camera
        CamMode(CAMM_OTHER, m, stage);
        return m;
    }
    if (stage == 1 || stage == 0x0A) {
        CmBypass();  // v3.84 FIX2: Room 302's first person
        CamMode(CAMM_R302, m, stage);
        return m;
    }
    __try {
        r = CamFrame(m, stage);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_camFault = 1;  // fail closed: the game's camera for this session
        CmBypass();  // v3.84 FIX2
        LogAnomaly("camera", "the over-the-shoulder camera faulted (code %08lX): the game's cameras for this session", GetExceptionCode());
        r = m;
    }
    return r;
}
static const DWORD g_camBack = 0x4F7086;
// 0x4F7080 (push ebp / mov ebp, esp / mov eax, [ebp+8]): the matrix argument goes through CamFilter
static __declspec(naked) void hkCamSet(void)
{
    __asm {
        push ecx
        push edx
        push dword ptr [esp + 12]  // the matrix
        call CamFilter
        add esp, 4
        pop edx
        pop ecx
        mov [esp + 4], eax
        push ebp                   // the three stolen instructions
        mov ebp, esp
        mov eax, [ebp + 8]
        jmp dword ptr [g_camBack]
    }
}
// [Camera] Fov (Playable Eileen v1.01): the world rig sets the gameplay FOV each frame through 0x4F70A0 at 0x50629D
// (a scripted shot's while [0x1084350] is set, else the room record's times the run zoom). With this camera on, Fov
// replaces the rig's, so rooms and running no longer zoom it; scripted shots, cutscenes and Room 302 keep theirs. The
// call goes on to 0x4F70A0 (SH4 Refined's own FOV hook: Option 4's 3rd Person FOV still scales it, as with Playable Eileen).
static void __cdecl CamFovC(float fov)
{
    g_camLastFov = fov;  // v3.87 M2
    if (g_camHooked && !g_camFault && g_cam.on && g_cam.fov > 0.0f && !*(volatile const DWORD *)0x1084350) {
        const DWORD stage = *(volatile const DWORD *)0xFD5A90;
        if (stage != 1 && stage != 0x0A) fov = g_cam.fov * CAM_DEG;
    }
    ((void(__cdecl *)(float))0x4F70A0)(fov);
}
static __declspec(naked) void hkCamFov(void)  // 0x50629D: was `call 4F70A0` (cdecl float); ecx / edx kept as the stock setter does
{
    __asm {
        push ecx
        push edx
        push dword ptr [esp + 12]  // the angle
        call CamFovC
        add esp, 4
        pop edx
        pop ecx
        ret
    }
}
// [Camera] FixedCameras (Playable Eileen v1.15): rooms place camera zone objects (type 0xB, tick 0x4CEA00) that set a
// one-shot scripted shot every frame while the player is inside: kind 1 eye / target through 0x5043F0 (call at 0x4CEA5A),
// kind 0 position / pitch / yaw through 0x504590 (0x4CEA76). With this camera showing and FixedCameras 0 both are skipped;
// every other scripted shot, cutscenes and Room 302 are untouched.
static int CamTakesZoneShot(void)
{
    static DWORD s_skips, s_tick;
    DWORD stage, now;
    if (!g_camHooked || g_camFault || !g_cam.on || g_cam.fixedCams) return 0;
    stage = *(volatile const DWORD *)0xFD5A90;
    if (stage == 1 || stage == 0x0A) return 0;
    ++s_skips;
    now = GetTickCount();
    if (now - s_tick > 10000) {  // at most one line per 10 s
        s_tick = now;
        LogV("camera: a room camera zone wanted the view; the over-the-shoulder camera kept it (%lu frame(s))", s_skips);
        s_skips = 0;
    }
    return 1;
}
static void __cdecl CamZoneShotEye(const float *eye, const float *target, float fov)  // replaces 0x5043F0 at 0x4CEA5A
{
    if (!CamTakesZoneShot()) ((void(__cdecl *)(const float *, const float *, float))0x5043F0)(eye, target, fov);
}
static void __cdecl CamZoneShotAngles(const float *pos, float pitch, float yaw, float fov)  // replaces 0x504590 at 0x4CEA76
{
    if (!CamTakesZoneShot()) ((void(__cdecl *)(const float *, float, float, float))0x504590)(pos, pitch, yaw, fov);
}

// ---------------------------------------------------------------- install (all or nothing per set, with rollback)
typedef struct { DWORD va; int len; BYTE b[8], stock[8]; } CamPatch;
static void CamBranch(CamPatch *p, DWORD va, BYTE op, const void *to, int len)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    p->va = va;
    p->len = len;
    memcpy(p->stock, (const void *)(ULONG_PTR)va, len);
    memset(p->b, 0x90, sizeof p->b);
    p->b[0] = op;
    memcpy(p->b + 1, &rel, 4);
}
static int CamApplySet(const CamPatch *p, int n, const char *what)
{
    int i, j;
    for (i = 0; i < n; ++i)
        if (!Poke(p[i].va, p[i].b, p[i].len) || memcmp((const void *)(ULONG_PTR)p[i].va, p[i].b, p[i].len)) {
            for (j = i; j >= 0; --j) Poke(p[j].va, p[j].stock, p[j].len);
            LogAnomaly("camera", "%s: %08lX could not be written: the set is rolled back", what, p[i].va);
            return 0;
        }
    return 1;
}
static void CamInstallHooks(const char *when)
{
    static const Site kFov = { 0x50629D, { 0xE8, 0xFE, 0x0D, 0xFF, 0xFF }, 5 };
    static const Site kZ1 = { 0x4CEA5A, { 0xE8, 0x91, 0x59, 0x03, 0x00 }, 5 }, kZ2 = { 0x4CEA76, { 0xE8, 0x15, 0x5B, 0x03, 0x00 }, 5 };
    CamPatch p[2];
    BYTE b6[6];
    if (g_camHooked) return;
    if (CamSiteState(b6) != CAMS_STOCK) {
        LogAnomaly("camera", "004F7080 is not stock (%s) when SH4 Refined's camera was to hook it: no camera", CamHex6(b6));
        InterlockedExchange(&g_camOwner, CAM_OWN_NONE);
        return;
    }
    CamBranch(&p[0], 0x4F7080, 0xE9, hkCamSet, 6);
    if (!CamApplySet(p, 1, "camera hook 004F7080")) {
        InterlockedExchange(&g_camOwner, CAM_OWN_NONE);
        return;
    }
    g_camSt.init = 0;
    g_camHooked = 1;
    if (SiteOk(&kFov)) {
        CamBranch(&p[0], 0x50629D, 0xE8, hkCamFov, 5);
        g_camFovOn = CamApplySet(p, 1, "camera fov 0050629D");
    } else {
        LogAnomaly("camera", "0050629D is not the stock `call 004F70A0` (another mod?): rooms still zoom the over-the-shoulder view");
    }
    if (SiteOk(&kZ1) && SiteOk(&kZ2)) {
        CamBranch(&p[0], 0x4CEA5A, 0xE8, CamZoneShotEye, 5);
        CamBranch(&p[1], 0x4CEA76, 0xE8, CamZoneShotAngles, 5);
        g_camZoneOn = CamApplySet(p, 2, "camera zones 004CEA5A / 004CEA76");
    } else {
        LogAnomaly("camera", "004CEA5A / 004CEA76 are not stock (another mod?): the rooms' fixed cameras still take the view");
    }
    Log("camera: SH4 Refined's over-the-shoulder camera is in (%s): 004F7080%s%s; [Camera] Enable %s", when,
        g_camFovOn ? ", Fov 0050629D" : "", g_camZoneOn ? ", camera zones 004CEA5A / 004CEA76" : "", g_cam.on ? "1" : "0");
}

// Who owns the view now (atTick: the first-tick re-check / the periodic check). Installs Refined's hooks when it is ours.
static void CamDecide(int atTick, const char *when)
{
    BYTE b6[6];
    int anomaly;
    const int site = CamSiteState(b6), was = (int)g_camOwner;
    const int peRan = CamPeRan(), peSite = CamPeListsSite();
    const int own = CamDecideOwner(site, g_camPe != NULL, g_camPeCode, peRan, peSite, atTick, &anomaly);
    if (own != was || !atTick) {
        static const char *const kSite[5] = { "stock", "a jmp into Playable Eileen's dsound.dll", "SH4 Refined's hook",
                                              "a jmp into another module", "other bytes" };
        LogV("camera: %s: the view belongs to %s (004F7080 %s [%s]; Playable Eileen %s v%lu.%lu%s, its patch list %lu range(s)%s)",
             when, kCamOwnerName[own], kSite[site], CamHex6(b6), g_camPe ? "loaded" : "not loaded", g_camPeVer >> 16,
             g_camPeVer & 0xFFFF, g_camPe ? (g_camPeCode ? " with its camera" : " without a camera") : "",
             g_camPeList ? g_camPeList->count : 0UL, peSite ? ", 004F7080 among them" : "");
        if (anomaly && site == CAMS_STOCK)
            LogAnomaly("camera", "Playable Eileen lists 004F7080 in its patches but the bytes are stock: nobody's camera hook is in");
        else if (anomaly)
            LogAnomaly("camera", "004F7080 holds another mod's code (%s; the cheat table's Over The Shoulder?): SH4 Refined's camera "
                       "stays out", CamHex6(b6));
    }
    InterlockedExchange(&g_camOwner, own);
    if (own == CAM_OWN_REFINED && !g_camHooked) {
        CamInstallHooks(when);  // also with Enable 0: the row turns it on live
        // a takeover in this session from a waiting / Playable Eileen state: the latest of its settings first
        if ((was == CAM_OWN_WAIT || was == CAM_OWN_PE) && CamImportPe("imported at the takeover") > 0) CamReadIni(0);
    }
    {
        const int now = (int)g_camOwner;  // (a failed install leaves nobody)
        if (now != was)
            Log("camera: the view belongs to %s%s", kCamOwnerName[now],
                now == CAM_OWN_PE ? ": its own camera menu and [Camera] in SH4PlayableEileen.ini apply; Option 6 shows its row greyed" :
                now == CAM_OWN_WAIT ? ": its dll has a camera and has not patched yet; decided again on the first game tick" : "");
    }
}

// Init (DllMain thread), before the Options tables are built
static void CameraInstall(void)
{
    char v[8];
    CamModRange(g_self, &g_camUsLo, &g_camUsHi);
    sprintf_s(g_camPeIni, sizeof g_camPeIni, "%sSH4PlayableEileen.ini", g_dir);
    CamProbePe();
    // the user's own settings, once: SH4Refined.ini made in this start, or one from before v3.33 (no [Camera] Enable)
    if (!g_iniFallback && (g_iniCreated || !GetPrivateProfileStringA("Camera", "Enable", "", v, sizeof v, g_iniPath))) {
        if (!CamImportPe("imported once")) LogV("camera: nothing to import (SH4PlayableEileen.ini has no [Camera]): SH4 Refined's defaults");
    }
    CamTexts();
    CamReadIni(1);
    CamReadPeEnable();
    CamDecide(0, "at start");
}

// ---------------------------------------------------------------- the dispatcher tick (0x4EF982, game thread)
// v3.33 REV333-CAM-001 (plan review 1): Playable Eileen's dll may load (and patch 004F7080) after SH4 Refined's start:
// look for it again before each ownership check, so its module range, version and patch list are current.
static void CamReprobe(const char *when)
{
    const HMODULE was = g_camPe;
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    if (was && ds == was) return;
    if (!was && !ds) return;
    CamProbePe();
    if (g_camPe != was) {
        Log("camera: %s: Playable Eileen's dll %s (v%lu.%lu%s)", when, g_camPe ? "found after start" : "gone",
            g_camPeVer >> 16, g_camPeVer & 0xFFFF, g_camPe ? (g_camPeCode ? ", with its camera" : ", without a camera") : "");
        CamReadPeEnable();
    }
}
static void CamIntegrity(void)
{
    static int s_gone, s_two, s_peGone, s_retry, s_late;
    BYTE b6[6];
    int site, own;
    CamReprobe("check");
    site = CamSiteState(b6);
    own = (int)g_camOwner;
    if (site == CAMS_JMP_PE && own != CAM_OWN_PE && s_late++ < 3) {  // REV333-CAM-001: it hooked after us
        CamDecide(1, "Playable Eileen hooked 004F7080 after start");
        return;
    }
    if (own == CAM_OWN_REFINED && g_camHooked && site != CAMS_JMP_US && !s_gone++)
        LogAnomaly("camera", "004F7080 is no longer SH4 Refined's hook (%s): another mod rewrote it", CamHex6(b6));
    if (own == CAM_OWN_REFINED && g_camHooked && CamPeListsSite() && !s_two++)
        LogAnomaly("camera", "two owners: Playable Eileen lists 004F7080 in its patches while SH4 Refined's hook is there");
    if (own == CAM_OWN_PE && site != CAMS_JMP_PE && !s_peGone++)
        LogAnomaly("camera", "Playable Eileen's camera hook at 004F7080 is gone (%s)", CamHex6(b6));
    if ((own == CAM_OWN_NONE || own == CAM_OWN_WAIT) && site == CAMS_STOCK && s_retry++ < 3) CamDecide(1, "the site is stock again");
}
static FILETIME g_camIniTime, g_camPeTime;
static void CamPoll(void)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!g_iniFallback && !MfEditPending() && GetFileAttributesExA(g_iniPath, GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &g_camIniTime)) {
        g_camIniTime = a.ftLastWriteTime;
        CamReadIni(0);
    }
    if (g_camPe && GetFileAttributesExA(g_camPeIni, GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &g_camPeTime)) {
        const LONG was = g_camPeEnable;
        g_camPeTime = a.ftLastWriteTime;
        CamReadPeEnable();
        if (g_camOwner == CAM_OWN_PE) {
            if (was != g_camPeEnable) LogV("camera: Playable Eileen's camera %s ([Camera] Enable in SH4PlayableEileen.ini)", g_camPeEnable ? "on" : "off");
            if (CamImportPe("kept in step while Playable Eileen's camera owns the view") > 0) CamReadIni(0);
        }
    }
}
static void CamTick(void)
{
    static DWORD s_poll, s_check;
    const DWORD now = GetTickCount();
    __try {
        if (!g_camRechecked) {
            g_camRechecked = 1;
            CamReprobe("first game tick");  // v3.33 REV333-CAM-001
            CamDecide(1, "first game tick");
            if (g_camOwner == CAM_OWN_REFINED && g_camPe && g_camPeCode && !CamPeListsSite())
                LogV("camera: Playable Eileen's dll has a camera but SH4 Refined's hook was in first: Refined's camera owns "
                     "the view (one owner); PE's own camera rows do nothing this session");
        }
        if (now - s_poll >= 1000) {
            s_poll = now;
            CamPoll();
        }
        StwTick();  // v3.89 W: our two calls in or out (walls.inc)
        if (now - s_check >= 5000) {
            s_check = now;
            CamIntegrity();
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_logged;
        if (!s_logged++) LogAnomaly("camera", "the camera's tick faulted (code %08lX)", GetExceptionCode());
    }
}

// ---------------------------------------------------------------- for other features (W3 No Clip's Fly)
// 1 while an over-the-shoulder camera is the gameplay view's choice: SH4 Refined's (its hook in, [Camera] Enable 1), or,
// while Refined defers, Playable Eileen's (its jmp at 004F7080 and its [Camera] Enable 1 in SH4PlayableEileen.ini, read
// once a second: up to 1 s late after a change in its menu). A setting-level answer, also true in the pause / Options
// (Fly's row greys on it); it does not see Room 302, scripted shots or cutscenes: CamOtsDriving does.
static int CamOtsOn(void)
{
    const int own = (int)g_camOwner;
    if (own == CAM_OWN_REFINED) return g_camHooked && !g_camFault && g_cam.on;
    if (own == CAM_OWN_PE) {
        BYTE b6[6];
        return g_camPeEnable && CamSiteState(b6) == CAMS_JMP_PE;
    }
    return 0;
}
// 1 while that camera drew the last gameplay frame. Refined's: its matrix was shown in the last 250 ms. Playable Eileen's
// (its state is not exported): CamOtsOn, not Room 302, no scripted shot pending ([0x1084350]) and the view set
// (0xFD5B00) differs from the rig's own matrix (0x10843B0), which is what its filter does.
static int CamOtsDriving(void)
{
    const int own = (int)g_camOwner;
    DWORD stage;
    if (own == CAM_OWN_REFINED) return CamOtsOn() && GetTickCount() - (DWORD)g_camShownTick < 250;
    if (own != CAM_OWN_PE || !CamOtsOn()) return 0;
    stage = *(volatile const DWORD *)0xFD5A90;
    if (stage == 1 || stage == 0x0A || *(volatile const DWORD *)0x1084350) return 0;
    return memcmp((const void *)0xFD5B00, (const void *)0x10843B0, 64) != 0;
}

// ---------------------------------------------------------------- the Options row and the pause page
// Left / Right / arrow clicks / Enter, as StepValue (0x524B60's tests and sound). 0 = nothing; *enter = Enter alone.
static int CamDir(int *enter)
{
    const int pad = ((Fn1)0x5542C0)(0), conf = ((Fn2)0x4F84A0)(0, 0x11);
    const int lc = *(int *)0x1092214 && ((Fn0)0x405490)(), rc = *(int *)0x1092218 && ((Fn0)0x405490)();
    *enter = 0;
    if (!conf && !lc && !rc && !(pad & 0x0C)) return 0;
    ((Fn1)0x56CC40)(0x9C43);  // the stock "value changed" sound
    if ((pad & 4) || lc) return -1;
    *enter = conf && !rc && !(pad & 8);
    return 1;
}
static int CamOurs(void) { return g_camOwner == CAM_OWN_REFINED && g_camHooked; }
// v3.37 CP337: row r's next value (dir -1 / +1; wrap 1 = Enter / a click: a range steps up and wraps), as Playable
// Eileen's PmStep writes it ("%g" of the option's value or grid point), saved at once. 1 = the value changed.
static int CamRowStep(int r, int dir, int wrap)
{
    const int k = (unsigned)r < CAMR_N ? kCamRowKey[r] : -1;
    char s[32], was[32];
    if (k < 0 || !CamOurs() || !dir) return 0;
    if (CamIsRange(r)) {
        CamFmt(s, sizeof s, CamStepRange(g_camRaw[k], kCamLo[r], kCamHi[r], kCamStep[r], dir, wrap));
    } else {
        const int n = kCamOptN[r];
        CamFmt(s, sizeof s, kCamOptVal[r][CamStepList(g_camIdx[r] >= n ? -1 : g_camIdx[r], n, dir)]);
    }
    strcpy_s(was, sizeof was, g_camTxt[k]);
    CamWriteKey(k, s);
    return strcmp(was, g_camTxt[k]) != 0;
}
// Option 6's Camera row: the OTS / Game switch (v3.37 CP337: Left / Right / Enter all switch it; the settings are the
// pause menu's Extra Menu > Camera). While Playable Eileen's camera owns the view: "Playable Eileen", greyed, inert;
// another mod on the site: "Unavailable".
static int __cdecl CamRow6In(BYTE *cfg, int count)
{
    int enter, dir;
    (void)cfg;
    (void)count;
    if (!CamOurs()) return 0;
    dir = CamDir(&enter);
    if (dir) CamWriteKey(CAMK_ENABLE, g_cam.on ? "0" : "1");
    return 0;
}
static int __cdecl CamRow6Get(void)
{
    const int own = (int)g_camOwner;
    if (own == CAM_OWN_REFINED && g_camHooked) return g_cam.on ? 0 : 1;
    return own == CAM_OWN_PE || own == CAM_OWN_WAIT ? 2 : 3;
}
static int __cdecl CamRow6Desc(void)
{
    const int own = (int)g_camOwner;
    if (own == CAM_OWN_REFINED && g_camHooked) return MSG_V53 + (g_cam.on ? OLT_CAM_VD_SHOULDER : OLT_CAM_VD_GAME);  // v3.53 OL1: a line per value
    return MSG_CAM0 + (own == CAM_OWN_PE || own == CAM_OWN_WAIT ? CAMT_ROWD_PE : CAMT_ROWD_NA);
}
static void CamFillRow(DWORD *r)  // Option 6, row EM_N + 1
{
    FillRow(r, CamRow6In, CamRow6Get, g_camRowIds, 4, MSG_CAM0 + CAMT_ROWL, CamRow6Desc);
}
// v3.37 CP337: the pause menu's Camera page (extramenu.inc) reads the rows through these: shown while SH4 Refined's
// camera owns the view (OTS or Game: its first row is the switch); r = 0 .. CAMR_N - 1 the settings, CAMR_N Back.
static int CamPauseOn(void) { return CamOurs(); }
static const BYTE *CamPauseTitle(void) { return g_txtCam[CAMT_TITLE]; }
static const BYTE *CamPauseLabel(int r) { return g_txtCam[CAMT_L0 + ((unsigned)r <= CAMR_N ? r : CAMR_N)]; }
static const BYTE *CamPauseDesc(int r) { return g_txtCam[CAMT_D0 + ((unsigned)r <= CAMR_N ? r : CAMR_N)]; }
static const BYTE *CamPauseValue(int r)  // the value shown now (the same text Option 6 and v3.33's page used)
{
    int i;
    if ((unsigned)r >= CAMR_N) return NULL;
    i = g_camIdx[r];
    if (i < 0 || i > g_camN[r] || (i == g_camN[r] && g_camCust[r] < 0)) i = 0;
    return CamText((int)g_camIds[r][i]);
}
static int CamPauseStep(int r, int dir, int wrap) { return CamRowStep(r, dir, wrap); }
// ---- v3.84 MC: Controls > Camera > Steering > Mouse Camera / Mouse Sensitivity (built here, layout.inc OlSrcNew; no origin
// page, not CAMR_* rows: Playable Eileen's import and the pause Camera page are untouched). Saved at once; "No" at the exit
// puts them back (CamDiscard). Mouse Camera greys as the other Steering rows (not our camera); Sensitivity also while it is Off.
static int Ol4Add(const char *s);       // layout.inc: the layout's text pool
static int OlCamGrey(int r);            // layout.inc: a Steering row is grey (not our camera / not Shoulder)
static int OlCamDesc(int r);            // layout.inc: its line then (the reason first)
// v3.84 MG1 (text pool): Sensitivity's value is ONE dynamic text, the id CAMT_SENS of this unit's own block (the way the weight
// rows show a value: every value slot holds the same id, the number is encoded when the row asks for its value), so the
// twenty values "1" .. "20" cost no pooled texts (they were 13 of the pool's 368)
#define CAMT_SENS (CAMT_MAX - 1)  // the last id of the MSG_CAM0 block (CamTexts hands out 224 of 256 from CAMT_VALS up)
static DWORD g_cmOnIds[2], g_cmOnLine[2], g_cmSensIds[CM_SENS_MAX], g_cmSensLine, g_cmGreyLine;
static int g_cmIdsMade;
static void CmIdsMake(void)
{
    int v;
    if (g_cmIdsMade) return;
    g_cmOnIds[0] = (DWORD)Ol4Add(OLW_STEERING_MOUSE_CAMERA_V_OFF);
    g_cmOnIds[1] = (DWORD)Ol4Add(OLW_STEERING_MOUSE_CAMERA_V_ON);
    g_cmOnLine[0] = (DWORD)Ol4Add(OLW_STEERING_MOUSE_CAMERA_VD_OFF);
    g_cmOnLine[1] = (DWORD)Ol4Add(OLW_STEERING_MOUSE_CAMERA_VD_ON);
    for (v = 0; v < CM_SENS_MAX; ++v) g_cmSensIds[v] = (DWORD)(MSG_CAM0 + CAMT_SENS);  // v3.84 MG1: one dynamic text (CmSensText)
    g_cmSensLine = (DWORD)Ol4Add(OLW_STEERING_MOUSE_SENSITIVITY_VD_6);  // one line for all twenty values (as Opacity)
    g_cmGreyLine = (DWORD)Ol4Add(OLW_STEERING_MOUSE_GREY);
    g_cmIdsMade = 1;
}
static int CmGet(int r) { return r == 0 ? (g_cmOn ? 1 : 0) : CamMouseLevel((int)g_cmSens) - 1; }  // the row's value index
static void CmSet(int r, int v, const char *from)  // r 0: Mouse Camera (v 0 / 1); 1: Sensitivity (v 1..20)
{
    char t[8];
    const LONG was = r == 0 ? g_cmOn : g_cmSens;
    if (r == 0 ? (v != 0 && v != 1) : (v < CM_SENS_MIN || v > CM_SENS_MAX)) return;
    if (v == (int)was) return;
    InterlockedExchange(r == 0 ? &g_cmOn : &g_cmSens, v);
    if (r == 0) strcpy_s(t, sizeof t, kCmOnName[v]);
    else sprintf_s(t, sizeof t, "%d", v);
    if (!g_iniFallback && !WritePrivateProfileStringA("Camera", r == 0 ? "MouseCamera" : "MouseSensitivity", t, g_iniPath))
        Log("camera: [Camera] %s=%s applies now but could not be saved in SH4Refined.ini (error %lu)", r == 0 ? "MouseCamera" : "MouseSensitivity", t, GetLastError());
    else
        Log("camera: [Camera] %s=%s (was %ld; %s)", r == 0 ? "MouseCamera" : "MouseSensitivity", t, (long)was, from);
}
static int CmGrey(int r) { return OlCamGrey(OL_CAM_TURN) || (r == 1 && !g_cmOn); }
static int CmRowIn(int r)
{
    int v;
    if (CmGrey(r)) return GreyRowBuzz();
    v = StepValue(CmGet(r), r == 0 ? 2 : CM_SENS_MAX);
    if (v >= 0) CmSet(r, r == 0 ? v : v + 1, "Options");
    return 0;
}
static int CmRowDesc(int r)
{
    CmIdsMake();
    if (OlCamGrey(OL_CAM_TURN)) return OlCamDesc(OL_CAM_TURN);
    if (r == 1) return (int)(g_cmOn ? g_cmSensLine : g_cmGreyLine);
    return (int)g_cmOnLine[CmGet(0)];
}
static int __cdecl CmIn0(BYTE *c, int k) { (void)c; (void)k; return CmRowIn(0); }
static int __cdecl CmIn1(BYTE *c, int k) { (void)c; (void)k; return CmRowIn(1); }
static int __cdecl CmGet0(void) { return CmGet(0); }
static void CmSensText(void)  // the value text the row shows: the number, written as the game asks for the row's value
{
    char s[8];
    sprintf_s(s, sizeof s, "%d", CamMouseLevel((int)g_cmSens));
    Encode(g_txtCam[CAMT_SENS], CAM_TXT, s);
}
static int __cdecl CmGet1(void) { CmSensText(); return CmGet(1); }  // v3.84 MG1: (was the bare CmGet(1); the text pool)
static int __cdecl CmDesc0(void) { return CmRowDesc(0); }
static int __cdecl CmDesc1(void) { return CmRowDesc(1); }
static void CmFillRow(int r, DWORD *r7, int label)  // layout.inc OlSrcNew: OLS_MOUSECAM (0) / OLS_MOUSESENS (1)
{
    CmIdsMake();
    if (r == 0) FillRow(r7, CmIn0, CmGet0, g_cmOnIds, 2, label, CmDesc0);
    else { CmSensText(); FillRow(r7, CmIn1, CmGet1, g_cmSensIds, CM_SENS_MAX, label, CmDesc1); }
}
static int CmRowChanged(int r) { return g_snapOn && (r == 0 ? g_cmOn != g_cmSnapOn : g_cmSens != g_cmSnapSens); }  // layout.inc OlSrcChanged
static int CmLkGrey(int page, int row)  // look.inc LkRowGrey: drawn grey
{
    const DWORD *t;
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    t = g_lpTable[page] + 7 * row;
    if (t[0] == (DWORD)(ULONG_PTR)CmIn0) return CmGrey(0);
    if (t[0] == (DWORD)(ULONG_PTR)CmIn1) return CmGrey(1);
    return 0;
}

// snapshot / changed / discard (ResetPages, PadChanged, RowChangedDraw, DiscardOwn)
static void CamSnapshot(void)
{
    int r;
    for (r = 0; r < CAMR_N; ++r) strcpy_s(g_camSnap[r], sizeof g_camSnap[r], g_camTxt[kCamRowKey[r]]);
    CamReadPeEnable();
    g_cmSnapOn = g_cmOn, g_cmSnapSens = g_cmSens;  // v3.84 MC
    StwSnapshot();  // v3.89 W
    McbOlSnapshot();  // v3.106.0 SFX
}
static int CamRowChanged(int row)
{
    return g_snapOn && CamOurs() && row >= 0 && row < CAMR_N && strcmp(g_camSnap[row], g_camTxt[kCamRowKey[row]]) != 0;
}
static int CamChanged(void)
{
    int r;
    for (r = 0; r < CAMR_N; ++r)
        if (CamRowChanged(r)) return 1;
    return CmRowChanged(0) || CmRowChanged(1) || StwRowChanged() || McbOlRowChanged(0) || McbOlRowChanged(1);  // v3.84 MC  // v3.89 W: + See Through Walls  // v3.106.0 SFX
}
static void CamDiscard(void)
{
    int r;
    if (g_snapOn) CmSet(0, (int)g_cmSnapOn, "Options: No at the exit"), CmSet(1, (int)g_cmSnapSens, "Options: No at the exit");  // v3.84 MC
    StwDiscard();  // v3.89 W
    McbOlDiscard();  // v3.106.0 SFX
    if (!g_snapOn || !CamOurs()) return;
    for (r = 0; r < CAMR_N; ++r)
        if (strcmp(g_camSnap[r], g_camTxt[kCamRowKey[r]])) CamWriteKey(kCamRowKey[r], g_camSnap[r]);
}
// The row draw's helpers: Option 6's Camera row is grey while Playable Eileen's (v3.37 CP337: no longer a submenu row)
static int CamRowGrey(int page, int row)  // v3.54 OL34: by the row's origin page (Option 6) and row
{
    return page == LP_CAM_PARENT && row == CAM_ROW6 && !CamOurs();
}
static int CamLongValW(int page, int row)  // "Playable Eileen" (15 characters) moves the value column
{
    int w;
    if (page != LP_CAM_PARENT || row != CAM_ROW6 || CamRow6Get() != 2) return 0;
    w = (int)(LabelW(WdBytes(g_txtCam[CAMT_ROWV0 + 2])) + 0.5f);
    return w > AF_COLW ? w : 0;  // v3.53 OL1: "Eileen" fits the column (only a long text moves it)
}
static int CamArrowShift(int page, int cur)  // -1 = not ours
{
    if (page == LP_CAM_PARENT && cur == CAM_ROW6) return CamRow6Get() == 3 ? 36 : 0;  // "Unavailable"
    return -1;
}
