// ================================================================ v3.62 SK362: the Spirit Vision key (Gameplay > Powers)
// The user (USER_FEEDBACK_v361, improvement 5): "Add a well thought out hotkey that will flash-fade world filter into spirit
// vision masterfully and that same hotkey combo does the same to turn it off. Make a timer option that will auto-shutdown
// spirit vision after a number of seconds when activated via the hotkey, and give it a cooldown timer too."
// Plan, the key's choice, the look under each filter and the live checklist: staging/v362_feedback/w10_spiritkey/PLAN.md.
// The pure rules: spiritkey_sim.h (test\spiritkey_test.c).
//
// The press: the key G (hidden [Gameplay] SpiritKeyBind: F1-F12, A-Z, 0-9, None), or both strafe buttons together
// (MoveLeft + MoveRight, the game's own actions 7 / 8, so the pad's LB + RB and the keyboard's Q + E alike, as the user
// bound them; hidden SpiritKeyPad=0 turns the chord off). G is no key of the game (input.ini, the stock table 0x5FF2E0),
// of Refined (F5 / F7 / F9, the hidden F10 / F11 tests, Ctrl+F12), of Playable Eileen (no keyboard key) or of the cheat
// table (F6, F12, Ctrl+F5 / F9, R / V / F, the numpad). A key the user binds in Buttons later is refused (logged). Both
// sticks pressed (the brief's example) is Evade + Map in GOG's layout and the user's input.ini: refused (PLAN.md 2).
// The flash: a white-gold wash swells from the middle of the screen over the old look (0.14 s); at its peak the Filter
// becomes Spirit Vision; the wash falls away over 0.6 s while a shimmering ring of light runs out to the corners and the
// plain picture (Filter Strength's plain copy, preview.inc PvFsGrab / PvFsMix) drains out of the spirit world. The same
// press (or Duration's end) runs it backwards into the user's own Filter; the cooldown then starts. Its colour follows the
// looks it joins (Night Vision's phosphor green, Night Mono's grey-white, Thermal's white-hot, Spirit Vision's pale blue).
// The Filter in use is g_fx[FX_FILTER] (every effect reads it, so Thermal's bodies, Item Shine, the bars' themes and the
// holy effects follow it); the user's own value stays in the ini and in g_skUser: the key never writes [ScreenEffects].
// Only in play: no press in a menu, a pause, a message, a cut-scene, a movie, a room load, the Game Over screen or the
// title; Duration, the flash and the cooldown count play time only (a pause freezes them). A cut-scene, the end of a
// session, a load, the title menu, Options opening and the row going Off end it at once, without a flash (the Filter back).
// No exe patch: the reads are byte-checked (0x554230 gPad.held, 0x4F82C0 the action masks, 0x407010 the key table 0x5FF2E0).
// Rows (MSG_V62 + 144 .. 159): Spirit Key Off / On, Spirit Duration Off / 10 / 20 / 30 / 60 s, Spirit Cooldown Off / 5 /
// 10 / 30 / 60 s ([Gameplay] SpiritKey / SpiritDuration / SpiritCooldown). Included by sh4windowmod.c after teleport.inc.
#include "spiritkey_sim.h"

#define SK_ROWS 3
static const char *const kSkIniKey[SK_ROWS] = { "SpiritKey", "SpiritDuration", "SpiritCooldown" };
static const int kSkCount[SK_ROWS] = { SKV_N, 5, 5 };  // v3.80 E1: Toggle Vision Off / Night Vision / Night Mono / Thermal Vision / Spirit Vision
typedef char SkTargetsFit[FXF_NV == 5 && FXF_NVMONO == 6 && FXF_THERMAL == 7 && FXF_GHOST == 8 && FXF_IRFILM == 11 ? 1 : -1];  // spiritkey_sim.h kSkTargetFx (v3.81 E1: + Infrared Vision)
typedef char SkTablesFit[SKV_N == 6 && SKL_N == 6 && FX_FILTERS == FXF_N ? 1 : -1];  // v3.81 E1: Off + five visions: one entry per vision in every table
static int g_skTgt;                      // v3.80 E1: the Filter this activation switches to (fixed at the press; 0 = none)
#define SK_SET_DEF 0  // Off  // v3.79 E1: Off for a new install (was On)
#define SK_DUR_DEF 3   // 30 s
#define SK_COOL_DEF 2  // 10 s
static volatile LONG g_skVal[SK_ROWS] = { SK_SET_DEF, SK_DUR_DEF, SK_COOL_DEF };
static LONG g_skSnap[SK_ROWS] = { SK_SET_DEF, SK_DUR_DEF, SK_COOL_DEF };
static int g_skUnsaved[SK_ROWS];
static int g_skVk = 'G', g_skPadOn = 1;  // hidden [Gameplay] SpiritKeyBind / SpiritKeyPad
static int g_skKeyTaken = -1;            // the key is refused: -2 one of Refined's / the cheat table's keys, else the game's entry
static int g_skReadsOk, g_skSaid;        // the three reads are stock; the first frame's summary line written
static SkState g_sk;
static SkChord g_skChord;
static int g_skUser = -1;                // the user's own Filter while the key's Spirit Vision is drawn (-1 = none)
static int g_skFrom = -1;                // the Filter the activation started from (the log)
static int g_skKeyDown;
static LONGLONG g_skLastQpc;
static float g_skSecs;                   // the ring's shimmer clock (play time)
static const char *g_skOutWhy = "";      // why the flash out began
static DWORD g_skKeyCheck;               // the last binding check (GetTickCount)
static int g_skDrawFaults;
static LONG g_skOns, g_skRefusals;       // this session's activations / refused presses (the log)
static volatile LONG g_skQ, g_skQRef, g_skQDraw, g_skQFix;
static LONG g_skLastFrame = -1;          // g_fxFrame at the last tick (-1 none yet)
#define SK_GAP_FRAMES 8                  // drawn frames without the tick that end the key's Spirit Vision
static void SkTextOn(void);              // the rows' part below: the Spirit Key row's On line (it names the key in use)

static int SkAvail(void) { return g_skReadsOk && g_qsTickOn && g_fxOn; }  // the tick and the scene pass are in
static const char *SkFilterName(int f) { return (unsigned)f < FX_FILTERS ? kFxName[FX_FILTER][f] : "?"; }
static int SkTarget(void) { return SkTargetOf((int)g_skVal[0]); }  // v3.80 E1: the chosen vision's Filter (0 = Off)
static int SkLookOf(int f)
{
    return f == FXF_NV ? SKL_NV : f == FXF_NVMONO ? SKL_MONO : f == FXF_THERMAL ? SKL_THERMAL : f == FXF_GHOST ? SKL_SPIRIT : f == FXF_IRFILM ? SKL_IR : SKL_PLAIN;
}

// ---------------------------------------------------------------- the game's state
// NULL = play (a press is taken, time counts); else why not. Values as the scene pass reads them (screenfx.inc
// FxSceneGate, quicksave.inc QsFrame): mode / step / state 0x1236D4C / 50 / 54, phase 0xFD5C20 (0 play, 1 a cut-scene,
// 2 an overlay), the frozen picture 0x12E3E2C, the overlay 0x107BF54, a data load 0xFD5A74, a room change 0xFD5AA0, a movie
// 0xECB1B4 (regen.inc).
static const char *SkNotLive(void)
{
    const int o = *(volatile int *)0x107BF54;
    if (*(volatile int *)0x1236D4C != 6 || *(volatile int *)0x1236D50 != 2) return "not in a game";
    if (*(volatile int *)0x1236D54 != 1) return "the end or the start of a session";
    if (*(volatile int *)0xFD5C20 != 0) return *(volatile int *)0xFD5C20 == 1 ? "a cut-scene" : "a pause or a menu";
    if (*(volatile int *)0x12E3E2C != 0) return "a pause or a menu";
    if (o != 0 && o != -1) return "a message or a menu";
    if (*(volatile int *)0xFD5A74 || *(volatile int *)0xFD5AA0 || *(volatile int *)0xECB1B4 || g_qsLoading) return "a load or a movie";
    return NULL;
}
// NULL = the key's Spirit Vision may go on; else why it ends now (no flash)
static const char *SkForceWhy(void)
{
    const int mode = *(volatile int *)0x1236D4C, state = *(volatile int *)0x1236D54;
    if (!g_skVal[0]) return "Toggle Vision Off";
    if (!SkAvail()) return "the scene pass is not in";
    if (mode != 6) return "the title menu";
    if (state == 2) return "the end of a session (Game Over, the results)";
    if (state == 0) return "a new session or a load";
    if (g_qsLoading) return "a Quick Load";
    if (*(volatile int *)0xFD5A74) return "a save load";  // v3.62 V362-003 (Codex SK362-001): startMode, set until the loaded save is applied
    if (*(volatile int *)0xECB1B4) return "a movie";       // v3.62 V362-003 (a stage change 0xFD5AA0 is play: the clock only pauses there)
    if (*(volatile int *)0xFD5C20 == 1) return "a cut-scene";
    if (g_sk.spirit && g_fx[FX_FILTER] != g_skTgt) return "the Filter was changed";  // v3.80 E1: for every target
    return NULL;
}

// ---------------------------------------------------------------- the switch (never written to the ini)
static void SkSwitch(int toSpirit)
{
    const int now = (int)g_fx[FX_FILTER];
    if (toSpirit) {  // (to the vision: the Filter fixed at the press, g_skTgt)
        g_skUser = now;
        InterlockedExchange(&g_fx[FX_FILTER], g_skTgt);
        return;
    }
    if (g_skUser >= 0 && g_skUser < FX_FILTERS && now == g_skTgt) {
        InterlockedExchange(&g_fx[FX_FILTER], g_skUser);
    } else if (g_skUser >= 0 && LogQuota(&g_skQFix, 5)) {  // (Options changed it: the user's new choice stays)
        Log("toggle vision: the Filter is %s now (not %s): kept (your Filter was %s)", SkFilterName(now), SkFilterName(g_skTgt), SkFilterName(g_skUser));
    }
    g_skUser = -1;
}
static void SkActs(int a, const char *forceWhy)
{
    if (a & SKA_STARTED) {
        g_skFrom = (int)g_fx[FX_FILTER];
        g_skTgt = SkTarget();  // v3.80 E1: fixed for this activation (a later row change ends it)
        ++g_skOns;
        if (LogQuota(&g_skQ, 300))
            Log("toggle vision: on (%ld this session) from %s: the flash in (%.2f s, %s at its peak, %.2f s); Duration %s, "
                "Cooldown %s", g_skOns, SkFilterName(g_skFrom), SK_T_TOTAL, SkFilterName(g_skTgt), SK_T_RISE, kSkDurIni[g_skVal[1]], kSkCoolIni[g_skVal[2]]);
    }
    if (a & SKA_TO_SPIRIT) SkSwitch(1);
    if (a & SKA_PRESSED_OUT) g_skOutWhy = "pressed again";
    if (a & SKA_TIMED_OUT) g_skOutWhy = "Duration ran out";
    if (a & SKA_TO_USER) SkSwitch(0);
    if ((a & SKA_ENDED) && LogQuota(&g_skQ, 300))
        Log("toggle vision: off (%s%s): the Filter is %s again; %s", (a & SKA_FORCED) ? "at once, no flash: " : "",
            (a & SKA_FORCED) ? (forceWhy ? forceWhy : "?") : g_skOutWhy, SkFilterName((int)g_fx[FX_FILTER]),
            g_sk.st == SKS_COOL ? "the cooldown starts" : "ready again");
    if ((a & SKA_READY) && !(a & SKA_ENDED)) LogV("toggle vision: the cooldown is over: ready");
}
// The end now, without a flash (Options opening, the row Off, the ini): the Filter back before anything reads it
static void SkEndNow(const char *why)
{
    const float cool = (float)kSkCoolS[g_skVal[2]];
    if (!SkActive(&g_sk)) return;
    SkActs(SkStep(&g_sk, 0.0f, 0, 0, 1, (float)kSkDurS[g_skVal[1]], cool), why);
}

// ---------------------------------------------------------------- the key and the chord
static const char *const kSkEntry[29] = { "Up", "Down", "Left", "Right", "Cancel", "Item", "Action", "Map", "Evade", "SkipDemo",
                                          "Pause", "Iteminfo", "MoveLeft", "RearCamera", "MoveRight", "Pose", "Run", "Enter",
                                          "ScrapBook", "the game's F5", "the game's F9", "TurnRight", "TurnLeft", "MoveForward",
                                          "MoveBackward", "CameraRight", "CameraLeft", "CameraUp", "CameraDown" };  // gInputPamNames order
// Is the key free? Refined's and the cheat table's keys, then the game's own table (gInputButtonKeys 0x5FF2E0: 29
// DirectInput codes, filled from input.ini by drc.dll; Buttons changes it). Logged when the answer changes.
static int MfKeyVk(void);  // v3.86 M1: menu.inc: the floating menu's key, 0 = none
static void SkKeyCheck(int force)
{
    const DWORD now = GetTickCount();
    int taken = -1;
    char name[8];
    if (!force && now - g_skKeyCheck < 2000) return;
    g_skKeyCheck = now;
    if (!g_skVk) {
        g_skKeyTaken = -1;
        return;
    }
    if (g_skVk == VK_F6 || g_skVk == VK_F12 || g_skVk == VK_F7 || g_skVk == g_fxKeyVk || (g_qsEnabled && (g_skVk == g_qsSaveVk ||
        g_skVk == g_qsLoadVk)) || (g_vibTest && g_skVk == VK_F10) || (g_subTest && g_skVk == VK_F11) ||
        g_skVk == MfKeyVk()) {  // v3.86 M1
        taken = -2;
    } else {
        const UINT dik = MapVirtualKeyA((UINT)g_skVk, 0 /*MAPVK_VK_TO_VSC*/);
        __try {
            taken = SkKeyBound((int)dik, (const int *)0x5FF2E0, 29);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            taken = -1;
        }
    }
    if (taken != g_skKeyTaken) {
        SkKeyName(g_skVk, name, sizeof name);
        if (taken == -2)
            Log("toggle vision: the key %s is one of Refined's or the cheat table's keys (F5 / F6 / F7 / F9 / F12, the tests' F10 / F11): "
                "not used (both strafe buttons %s)", name, g_skPadOn ? "still work" : "are off too: [Gameplay] SpiritKeyPad=0");
        else if (taken >= 0)
            Log("toggle vision: the key %s is bound to the game's %s (Buttons): not used while it is (both strafe buttons %s)", name,
                kSkEntry[taken], g_skPadOn ? "still work" : "are off too: [Gameplay] SpiritKeyPad=0");
        else if (g_skKeyTaken != -1)
            Log("toggle vision: the key %s is free again: used", name);
        g_skKeyTaken = taken;
        SkTextOn();  // (the Spirit Key row's On line names the key only while it is used)
    }
}
// 1 = a press this frame (the key's edge or the chord; consumed in every state, taken only in play)
static int SkReadPress(void)
{
    int key = 0, chord = 0;
    if (g_skVk && g_skKeyTaken == -1) {
        const int down = InFront() && (GetAsyncKeyState(g_skVk) & 0x8000) != 0 &&
                         !((GetAsyncKeyState(VK_CONTROL) | GetAsyncKeyState(VK_MENU)) & 0x8000);  // (Shift is Run: allowed)
        key = down && !g_skKeyDown;
        g_skKeyDown = down;
    }
    if (g_skPadOn) {  // MoveLeft / MoveRight: the game's own actions 7 / 8 (gInputActionMask 0x107A1A0) on gPad.held 0x1236C30
        const DWORD held = *(volatile const DWORD *)0x1236C30, mL = *(volatile const DWORD *)(0x107A1A0 + 4 * 7),
                    mR = *(volatile const DWORD *)(0x107A1A0 + 4 * 8);
        chord = SkChordStep(&g_skChord, GetTickCount(), mL && (held & mL) == mL, mR && (held & mR) == mR);
    }
    return key || chord;
}

// ---------------------------------------------------------------- every frame (quicksave.inc QsTick, the game thread)
static void SkSay(void)  // the first frame's summary (everything is installed by then)
{
    char name[8];
    g_skSaid = 1;
    SkKeyName(g_skVk, name, sizeof name);
    Log("toggle vision: %s; [Gameplay] SpiritKey %s, Duration %s, Cooldown %s; the key %s%s, both strafe buttons (MoveLeft + MoveRight, "
        "masks %08lX / %08lX) within %d ms %s; the flash %.2f s in, %.2f s out, the drain from Filter Strength's plain copy",
        SkAvail() ? "ready" : !g_skReadsOk ? "OFF (a read site is not the game's code)" : !g_qsTickOn ? "OFF (the 004EF982 tick is not in)" :
        "OFF (the scene pass 004EFBFD is not in)", kSkSetIni[g_skVal[0]], kSkDurIni[g_skVal[1]], kSkCoolIni[g_skVal[2]],
        name[0] ? name : "none", g_skKeyTaken != -1 ? " (taken: not used)" : "", *(volatile const DWORD *)(0x107A1A0 + 4 * 7),
        *(volatile const DWORD *)(0x107A1A0 + 4 * 8), SK_CHORD_MS, g_skPadOn ? "on" : "off ([Gameplay] SpiritKeyPad=0)",
        SK_T_TOTAL, SK_T_TOTAL);
}
static void SkFrameC(void)
{
    const LONGLONG now = FxClock();
    const char *notLive, *force;
    float dt = 0.0f;
    int press, a;
    const LONG frame = g_fxFrame;
    if (g_skLastQpc && g_fxQf.QuadPart) dt = (float)((double)(now - g_skLastQpc) / (double)g_fxQf.QuadPart);
    g_skLastQpc = now;
    // This tick runs only in the game frame (state 1: play, cut-scenes, the pause, in-game menus); the end screens (state 2),
    // the title menu and the next session's start never reach it. The post pass counts every drawn frame (g_fxFrame): frames
    // drawn without this tick mean the game left play for one of those, so the key's Spirit Vision ends there.
    if (SkActive(&g_sk) && g_skLastFrame >= 0 && frame - g_skLastFrame > SK_GAP_FRAMES)
        SkEndNow("the game frame did not run (the end of a session, the title menu or a movie)");
    g_skLastFrame = frame;
    if (!g_skSaid) SkSay();
    SkKeyCheck(0);
    press = SkReadPress();
    if (!SkAvail()) {
        if (SkActive(&g_sk)) SkEndNow("the scene pass is not in");
        return;
    }
    notLive = SkNotLive();
    force = SkForceWhy();
    if (press && !g_skVal[0]) press = 0;
    if (press && notLive) {
        if (LogQuota(&g_skQRef, 40)) LogV("toggle vision: a press in %s: nothing (only in play)", notLive);
        press = 0;
    }
    if (press && g_sk.st == SKS_IDLE && SkTarget() && g_fx[FX_FILTER] == SkTarget()) {  // (the user's own Filter is the vision already)
        char own[48];
        SkOwnText(own, sizeof own, (int)g_skVal[0]);
        if (LogQuota(&g_skQRef, 40)) LogV("toggle vision: a press: your Filter is %s already: nothing", kSkShow[g_skVal[0]]);
        QsSay(own, 0);
        press = 0;
    }
    a = SkStep(&g_sk, dt, notLive == NULL, press, force != NULL, (float)kSkDurS[g_skVal[1]], (float)kSkCoolS[g_skVal[2]]);
    SkActs(a, force);
    if (a & SKA_REFUSED) {
        char msg[48];
        const int left = (int)ceilf(g_sk.cool);
        ++g_skRefusals;
        SkRestText(msg, sizeof msg, left);
        QsSay(msg, 0);
        if (LogQuota(&g_skQRef, 40)) LogV("toggle vision: a press while cooling down (%.1f s left; %ld refused this session)", g_sk.cool, g_skRefusals);
    }
    if (!notLive && dt > 0.0f) g_skSecs += dt < SK_DT_MAX ? dt : SK_DT_MAX;
}
static void SkFrame(void)
{
    __try {
        SkFrameC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_faults;
        if (++s_faults <= 3) LogAnomaly("spirit key", "the frame faulted (%d of 3)%s", s_faults, s_faults >= 3 ? ": off for the session" : "");
        if (s_faults >= 3) {
            g_skReadsOk = 0;
            if (g_sk.spirit) SkSwitch(0);
            SkReset(&g_sk);
        }
    }
}
// sh4windowmod.c ResetPages (every Options opening, before its snapshot): the user's own Filter on the page and in the ini
static void SkOptionsOpen(void)
{
    SkEndNow("Options opened");
    SkKeyCheck(1);
}

// ---------------------------------------------------------------- the flash (screenfx.inc FxSceneFrame, after the filter)
#define SK_NA 40      // segments round the middle
#define SK_NR 12      // rings out to SK_RMAX
#define SK_RMAX 1.2f  // (1 = a corner)
static SpVtx g_skStrip[(SK_NA + 1) * 2];
static DWORD SkArgb(float a, const float rgb[3])
{
    return (DWORD)(SkSat(a) * 255.0f + 0.5f) << 24 | (DWORD)(SkSat(rgb[0]) * 255.0f + 0.5f) << 16 |
           (DWORD)(SkSat(rgb[1]) * 255.0f + 0.5f) << 8 | (DWORD)(SkSat(rgb[2]) * 255.0f + 0.5f);
}
static void SkVertex(SpVtx *v, float cx, float cy, float hd, float r, float ang, int ph, float u, const float wc[3], const float rc[3])
{
    const float w = SkWash(ph, u, r), g = SkRing(ph, u, r, ang, g_skSecs), a = SkFlashA(ph, u, r, ang, g_skSecs);
    float c[3];
    int i;
    for (i = 0; i < 3; ++i) c[i] = w + g > 1e-6f ? (wc[i] * w + rc[i] * g) / (w + g) : wc[i];
    v->x = cx + cosf(ang) * r * hd - 0.5f;
    v->y = cy + sinf(ang) * r * hd - 0.5f;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->c = SkArgb(a, c);
    v->u = v->v = 0.0f;
}
static void SkDrawC(void *dev, int ph, float u, int in)
{
    const float w = FxW(), h = FxH(), cx = w * 0.5f, cy = h * 0.5f, hd = sqrtf(cx * cx + cy * cy);
    const int look = SkLookOf(in ? g_skFrom : (g_skUser >= 0 ? g_skUser : (int)g_fx[FX_FILTER]));
    float wc[3], rc[3];
    int k, j;
    SkFlashRgbV(ph, u, in, look, SkLookOf(g_skTgt), wc);  // v3.80 E1: the chosen vision's light
    SkRingRgb(wc, rc);
    FxBase(dev);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // FVF XYZRHW | DIFFUSE | TEX1 (no texture: the colour is the vertex's)
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1 /*COLOROP*/, 1 /*DISABLE*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    for (k = 0; k < SK_NR; ++k) {  // one strip a ring: inner and outer radius, all the way round
        const float r0 = SK_RMAX * k / SK_NR, r1 = SK_RMAX * (k + 1) / SK_NR;
        for (j = 0; j <= SK_NA; ++j) {
            const float ang = 6.2831853f * j / SK_NA;
            SkVertex(&g_skStrip[2 * j], cx, cy, hd, r0, ang, ph, u, wc, rc);
            SkVertex(&g_skStrip[2 * j + 1], cx, cy, hd, r1, ang, ph, u, wc, rc);
        }
        ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, SK_NA * 2, g_skStrip, sizeof(SpVtx));
    }
}
static void SkSceneDraw(void)
{
    void *dev = DEV;
    FxSaved sv;
    float u;
    int in, ph;
    if (!g_skReadsOk || g_skDrawFaults >= 3 || !dev) return;
    ph = SkPhase(&g_sk, &u, &in);
    if (!ph || SkNotLive()) return;  // (never into a pause's frozen picture: the capture frame is not live)
    if (!*(void *volatile *)0x13DC3A0 || !FxOnBackBuffer(dev) || !FxSave(dev, &sv, 0)) return;
    __try {
        SkDrawC(dev, ph, u, in);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ++g_skDrawFaults;
        if (LogQuota(&g_skQDraw, 3))
            LogAnomaly("spirit key", "the flash's draw faulted (%d of 3)%s", g_skDrawFaults, g_skDrawFaults >= 3 ? ": no flash for the session "
                       "(the switch still happens)" : "");
    }
    FxRestore(dev, &sv);
}
// preview.inc PvFsGrab / PvFsMix / PvFrameEnd: the drain lays Filter Strength's plain copy back over Spirit Vision
static float SkDrainNow(void)
{
    float u;
    int in;
    const int ph = SkPhase(&g_sk, &u, &in);
    if (!g_skReadsOk || !g_sk.spirit || g_skTgt != FXF_GHOST || g_fx[FX_FILTER] != FXF_GHOST || SkNotLive()) return 0.0f;  // v3.80 E1: Spirit Vision only
    return SkMixA(ph, u, in);
}
static int SkWantsCopy(int f) { return f == FXF_GHOST && SkDrainNow() > 0.0f; }  // PvFsGrab: copy the plain frame this frame
static float SkMixAlpha(float a) { const float m = SkDrainNow(); return m > a ? m : a; }  // PvFsMix: the larger of the two
static int SkKeepCopy(void) { return g_sk.st == SKS_IN && g_skTgt == FXF_GHOST; }  // PvFrameEnd: keep the copy through the flash in (then released); Spirit Vision only

// ---------------------------------------------------------------- the rows (Gameplay > Powers; the Special origin page)
enum { SKM_KEY_L, SKM_DUR_L, SKM_COOL_L, SKM_DUR_D, SKM_COOL_D, SKM_V_OFF, SKM_V_5, SKM_V_10, SKM_V_20, SKM_V_30,
       SKM_V_60, SKM_KEY_OFF, SKM_KEY_ON, SKM_GREY, SKM_NA, SKM_N };  // MSG_V62 + 144 .. 159 (BRIEF_COMMON: w10's ids)
typedef char SkTextsFit[SKM_N <= 16 ? 1 : -1];
// v3.80 E1: the four visions' value words, MSG_V65 + 151 .. 154 (IDS_380: E1's range 151 .. 170; sh4windowmod.c MsgText routes them here)
#define SK_V65_V0 151
#define SK_V65_N 5  // v3.81 E1: + Infrared Vision (151 .. 155)
static BYTE g_txtSk[SKM_N][96];
static BYTE g_txtSkV[SK_V65_N][32];
typedef char SkWordsFit[SK_V65_N + 1 == SKV_N ? 1 : -1];  // v3.81 E1: one value word per vision
static DWORD g_skIds[SK_ROWS][SKV_N];  // v3.81 E1: 6 values on row 0 (was 5)
static int g_skRow[SK_ROWS] = { -1, -1, -1 };  // their rows on the Special origin page (gameplay.inc GpBuildPages)
static volatile LONG g_skQIn;
static const BYTE *SkText(int id)
{
    const int i = id - (MSG_V62 + 144), j = id - (MSG_V65 + SK_V65_V0);
    if (j >= 0 && j < SK_V65_N) return g_txtSkV[j];
    return g_txtSk[i >= 0 && i < SKM_N ? i : SKM_NA];
}
static void SkTextOn(void)  // the On line names the vision and the key in use (v3.80 E1: "<Vision>: G, or both strafe buttons together.")
{
    char d[96], name[8];
    const char *const vis = kSkShow[g_skVal[0] > 0 && g_skVal[0] < SKV_N ? g_skVal[0] : SKV_SPIRIT];
    SkKeyName(g_skVk, name, sizeof name);
    if (name[0] && g_skKeyTaken == -1 && g_skPadOn) sprintf_s(d, sizeof d, OLW_SK_ON_KEYPAD, vis, name);
    else if (name[0] && g_skKeyTaken == -1) sprintf_s(d, sizeof d, OLW_SK_ON_KEY, vis, name);
    else if (g_skPadOn) sprintf_s(d, sizeof d, OLW_SK_ON_PAD, vis);
    else sprintf_s(d, sizeof d, OLW_SK_ON_NONE, vis);
    Encode(g_txtSk[SKM_KEY_ON], sizeof g_txtSk[0], d);
}
static void SkTexts(void)  // gameplay.inc GpTexts (before the Options tables)
{
    static const int kDurV[5] = { SKM_V_OFF, SKM_V_10, SKM_V_20, SKM_V_30, SKM_V_60 }, kCoolV[5] = { SKM_V_OFF, SKM_V_5, SKM_V_10, SKM_V_30, SKM_V_60 };
    int v;
    Encode(g_txtSk[SKM_KEY_L], sizeof g_txtSk[0], OLW_EFFECTS_TOGGLE_VISION_L);  // v3.64 OL364
    Encode(g_txtSk[SKM_DUR_L], sizeof g_txtSk[0], OLW_SETUP_VISION_DURATION_L);  // v3.64 OL364
    Encode(g_txtSk[SKM_COOL_L], sizeof g_txtSk[0], OLW_SETUP_VISION_COOLDOWN_L);  // v3.64 OL364
    Encode(g_txtSk[SKM_DUR_D], sizeof g_txtSk[0], OLW_SETUP_VISION_DURATION_D);  // v3.64 OL364
    Encode(g_txtSk[SKM_COOL_D], sizeof g_txtSk[0], OLW_SETUP_VISION_COOLDOWN_D);  // v3.64 OL364
    Encode(g_txtSk[SKM_V_OFF], sizeof g_txtSk[0], OLW_EFFECTS_TOGGLE_VISION_V_OFF);  // v3.64 OL364
    Encode(g_txtSkV[0], sizeof g_txtSkV[0], OLW_EFFECTS_TOGGLE_VISION_V_NIGHT_VISION);  // v3.80 E1
    Encode(g_txtSkV[1], sizeof g_txtSkV[0], OLW_EFFECTS_TOGGLE_VISION_V_NIGHT_MONO);
    Encode(g_txtSkV[2], sizeof g_txtSkV[0], OLW_EFFECTS_TOGGLE_VISION_V_THERMAL_VISION);
    Encode(g_txtSkV[3], sizeof g_txtSkV[0], OLW_EFFECTS_TOGGLE_VISION_V_SPIRIT_VISION);
    Encode(g_txtSkV[4], sizeof g_txtSkV[0], OLW_EFFECTS_TOGGLE_VISION_V_INFRARED_VISION);  // v3.81 E1
    Encode(g_txtSk[SKM_V_5], sizeof g_txtSk[0], OLW_SETUP_VISION_COOLDOWN_V_5_S);  // v3.64 OL364
    Encode(g_txtSk[SKM_V_10], sizeof g_txtSk[0], OLW_SETUP_VISION_DURATION_V_10_S);  // v3.64 OL364
    Encode(g_txtSk[SKM_V_20], sizeof g_txtSk[0], OLW_SETUP_VISION_DURATION_V_20_S);  // v3.64 OL364
    Encode(g_txtSk[SKM_V_30], sizeof g_txtSk[0], OLW_SETUP_VISION_DURATION_V_30_S);  // v3.64 OL364
    Encode(g_txtSk[SKM_V_60], sizeof g_txtSk[0], OLW_SETUP_VISION_DURATION_V_60_S);  // v3.64 OL364
    Encode(g_txtSk[SKM_KEY_OFF], sizeof g_txtSk[0], OLW_EFFECTS_TOGGLE_VISION_VD_OFF);  // v3.64 OL364
    Encode(g_txtSk[SKM_GREY], sizeof g_txtSk[0], OLW_SK_NEEDS_KEY);
    Encode(g_txtSk[SKM_NA], sizeof g_txtSk[0], OLW_NA_GAME);
    SkTextOn();
    g_skIds[0][0] = MSG_V62 + 144 + SKM_V_OFF;
    for (v = 1; v < SKV_N; ++v) g_skIds[0][v] = MSG_V65 + SK_V65_V0 + v - 1;
    for (v = 0; v < 5; ++v) g_skIds[1][v] = MSG_V62 + 144 + kDurV[v], g_skIds[2][v] = MSG_V62 + 144 + kCoolV[v];
}
static void SkSetLocked(int k, int v, const char *from)  // (under GpLock where the callers hold it; the game thread)
{
    const LONG was = g_skVal[k];
    if (k < 0 || k >= SK_ROWS || v < 0 || v >= kSkCount[k]) return;
    InterlockedExchange(&g_skVal[k], v);
    g_skUnsaved[k] = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", kSkIniKey[k], k == 0 ? kSkSetIni[v] : k == 1 ? kSkDurIni[v] : kSkCoolIni[v],
                                                      g_iniPath)) {
        g_skUnsaved[k] = 1;
        Log("toggle vision: [Gameplay] %s %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)", kSkIniKey[k],
            k == 0 ? kSkSetIni[v] : k == 1 ? kSkDurIni[v] : kSkCoolIni[v], k == 0 ? kSkSetIni[was] : k == 1 ? kSkDurIni[was] : kSkCoolIni[was],
            from, GetLastError());
    } else if (LogQuota(&g_skQIn, 200)) {
        Log("toggle vision: [Gameplay] %s %s (was %s; %s)", kSkIniKey[k], k == 0 ? kSkSetIni[v] : k == 1 ? kSkDurIni[v] : kSkCoolIni[v],
            k == 0 ? kSkSetIni[was] : k == 1 ? kSkDurIni[was] : kSkCoolIni[was], from);
    }
    if (k == 0 && v != was) {  // v3.80 E1: another vision (or Off) ends the running one at once
        SkEndNow(v ? "Toggle Vision changed" : "Toggle Vision Off");
        SkTextOn();
    }
}
static int SkStepRow(int k)
{
    int v;
    if (!SkAvail()) {
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: nothing to change
    }
    if (k && !g_skVal[0]) {  // grey while Toggle Vision is Off (look.inc LkRowGrey asks SkLkGrey): the key does nothing
        if ((((Fn2)0x4F84A0)(0, 0x11) || (((int(__cdecl *)(int))0x5542C0)(0) & 0xC)) && LogQuota(&g_skQIn, 200))
            LogV("toggle vision: %s is grey (Toggle Vision Off): the key did nothing", kSkIniKey[k]);
        return GreyRowBuzz();  // v3.82 fix MENU-04: the standard grey-row buzz (once per press)
    }
    v = StepValue((int)g_skVal[k], kSkCount[k]);
    if (v >= 0) {
        GpLock();
        SkSetLocked(k, v, "Options");
        GpUnlock();
    }
    return 0;
}
static int __cdecl SkInKey(BYTE *cfg, int count) { (void)cfg; (void)count; return SkStepRow(0); }
static int __cdecl SkInDur(BYTE *cfg, int count) { (void)cfg; (void)count; return SkStepRow(1); }
static int __cdecl SkInCool(BYTE *cfg, int count) { (void)cfg; (void)count; return SkStepRow(2); }
static int __cdecl SkGetKey(void) { return SkAvail() ? (int)g_skVal[0] : 0; }  // unavailable: shown Off
static int __cdecl SkGetDur(void) { return (int)g_skVal[1]; }
static int __cdecl SkGetCool(void) { return (int)g_skVal[2]; }
static int __cdecl SkDescKey(void) { return MSG_V62 + 144 + (!SkAvail() ? SKM_NA : g_skVal[0] ? SKM_KEY_ON : SKM_KEY_OFF); }
// Duration / Cooldown answer the row's line: vlines.inc then answers the plan's line of the value shown
static int __cdecl SkDescDur(void) { return MSG_V62 + 144 + (!SkAvail() ? SKM_NA : !g_skVal[0] ? SKM_GREY : SKM_DUR_D); }
static int __cdecl SkDescCool(void) { return MSG_V62 + 144 + (!SkAvail() ? SKM_NA : !g_skVal[0] ? SKM_GREY : SKM_COOL_D); }
// gameplay.inc GpBuildPages: the three rows under Ghost Teleport (rowMap[] = -1: GpRowChanged asks SkRowChanged)
static void SkFillRows(DWORD *t, int *n, int *rowMap)
{
    static const void *const kIn[SK_ROWS] = { SkInKey, SkInDur, SkInCool };
    static const void *const kGet[SK_ROWS] = { SkGetKey, SkGetDur, SkGetCool };
    static const void *const kDesc[SK_ROWS] = { SkDescKey, SkDescDur, SkDescCool };
    static const int kLabel[SK_ROWS] = { SKM_KEY_L, SKM_DUR_L, SKM_COOL_L };
    int k;
    for (k = 0; k < SK_ROWS; ++k) {
        g_skRow[k] = *n;
        rowMap[*n] = -1;
        FillRow(t + 7 * (*n)++, kIn[k], kGet[k], g_skIds[k], kSkCount[k], MSG_V62 + 144 + kLabel[k], kDesc[k]);
    }
}
static int SkRowChanged(int row)  // -1 = not one of these rows
{
    int k;
    for (k = 0; k < SK_ROWS; ++k)
        if (row >= 0 && row == g_skRow[k]) return g_snapOn && g_skVal[k] != g_skSnap[k];
    return -1;
}
static void SkSnapshot(void)  // under GpLock (GpSnapshot)
{
    int k;
    for (k = 0; k < SK_ROWS; ++k) g_skSnap[k] = g_skVal[k];
}
static int SkChanged(void)
{
    int k;
    for (k = 0; k < SK_ROWS; ++k)
        if (g_skVal[k] != g_skSnap[k]) return 1;
    return 0;
}
static void SkDiscard(void)  // under GpLock (GpDiscard: "No" at the exit)
{
    int k;
    for (k = 0; k < SK_ROWS; ++k)
        if (g_skVal[k] != g_skSnap[k]) SkSetLocked(k, (int)g_skSnap[k], "Options: No at the exit");
}
// look.inc LkRowGrey: Duration and Cooldown are grey while Spirit Key is Off (the record found by its input, as LkDepOfRow)
static int SkLkGrey(int page, int row)
{
    const DWORD *r;
    if (g_skVal[0] || (unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    r = g_lpTable[page] + 7 * row;
    return r[0] == (DWORD)(ULONG_PTR)SkInDur || r[0] == (DWORD)(ULONG_PTR)SkInCool;
}

// ---------------------------------------------------------------- the ini (gameplay.inc GpReadIni / GpIniReread)
static int SkParse(int k, const char *buf, int *known)
{
    if (k == 0) {  // v3.80 E1: Off / Night Vision / Night Vision Mono / Thermal / Spirit Vision; the old On / 1 = Spirit Vision (the ini is not rewritten)
        const int v = SkVisionParse(buf, known);
        return *known ? v : SK_SET_DEF;
    }
    return k == 1 ? SkSecsParse(buf, kSkDurS, 5, SK_DUR_DEF, known) : SkSecsParse(buf, kSkCoolS, 5, SK_COOL_DEF, known);
}
static void SkReadHidden(void)
{
    char buf[32];
    int vk, ok;
    GetPrivateProfileStringA("Gameplay", "SpiritKeyBind", "G", buf, sizeof buf, g_iniPath);
    ok = SkKeyParse(buf, 'G', &vk);
    if (!ok) Log("toggle vision: [Gameplay] SpiritKeyBind=%s is not F1-F12, A-Z, 0-9 or None: G", buf);
    if (vk != g_skVk && g_skSaid) Log("toggle vision: [Gameplay] SpiritKeyBind read again: %s", buf);
    g_skVk = vk;
    vk = GetPrivateProfileIntA("Gameplay", "SpiritKeyPad", 1, g_iniPath) != 0;
    if (vk != g_skPadOn && g_skSaid) Log("toggle vision: [Gameplay] SpiritKeyPad read again: %d", vk);
    g_skPadOn = vk;
    SkKeyCheck(1);
    SkTextOn();
}
static void SkReadIni(void)
{
    char buf[32];
    int k, known;
    for (k = 0; k < SK_ROWS; ++k) {
        IniStr("Gameplay", kSkIniKey[k], buf, sizeof buf);  // (missing: added with its default, kIniKeys)
        g_skVal[k] = SkParse(k, buf, &known);
        g_skSnap[k] = g_skVal[k];
        if (!known)
            Log("toggle vision: [Gameplay] %s=%s is not one of its values: %s", kSkIniKey[k], buf,
                k == 0 ? kSkSetIni[g_skVal[k]] : k == 1 ? kSkDurIni[g_skVal[k]] : kSkCoolIni[g_skVal[k]]);
    }
    if (!g_iniFallback) SkReadHidden();
    SkTextOn();
}
static void SkIniReread(void)  // under GpLock
{
    char buf[32];
    int k, v, known;
    if (g_iniFallback) return;
    for (k = 0; k < SK_ROWS; ++k) {
        if (g_skUnsaved[k]) continue;  // (an unsaved menu value is not undone by the file)
        GetPrivateProfileStringA("Gameplay", kSkIniKey[k], k == 0 ? kSkSetIni[g_skVal[k]] : k == 1 ? kSkDurIni[g_skVal[k]] :
                                 kSkCoolIni[g_skVal[k]], buf, sizeof buf, g_iniPath);
        v = SkParse(k, buf, &known);
        if (v == (int)g_skVal[k]) continue;
        InterlockedExchange(&g_skVal[k], v);
        g_skSnap[k] = v;
        Log("toggle vision: [Gameplay] %s read again: %s", kSkIniKey[k], k == 0 ? kSkSetIni[v] : k == 1 ? kSkDurIni[v] : kSkCoolIni[v]);
        if (k == 0) {  // v3.80 E1: any change of the vision ends the running one
            SkEndNow(v ? "[Gameplay] SpiritKey changed" : "[Gameplay] SpiritKey Off");
            SkTextOn();
        }
    }
    SkReadHidden();
}
static void SkInstall(void)  // gameplay.inc GameplayInstall (after the ini read): no exe patch, the reads byte-checked
{
    static const Site kRead[] = {
        { 0x554230, { 0x8B, 0x4C, 0x24, 0x04, 0x33, 0xC0, 0x85, 0xC9, 0x8B, 0x0D, 0x30, 0x6C, 0x23, 0x01 }, 14 },  // gPad.held 0x1236C30
        { 0x4F82C0, { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x04, 0x85, 0xA0, 0xA1, 0x07, 0x01, 0xC3 }, 12 },  // gInputActionMask 0x107A1A0
        { 0x407010, { 0x39, 0x3C, 0x8D, 0xE0, 0xF2, 0x5F, 0x00 }, 7 },  // KeyEvent 0x406FF0: cmp [ecx*4+5FF2E0h],edi (the key table)
    };
    int i, ok = 1;
    for (i = 0; i < (int)(sizeof kRead / sizeof kRead[0]); ++i)
        if (!SiteOk(&kRead[i])) {
            Log("toggle vision: %08lX is not the game's code (another mod?): the key does nothing", kRead[i].va);
            ok = 0;
        }
    SkReset(&g_sk);
    SkChordReset(&g_skChord);
    g_skReadsOk = ok;
}
