// ================================================================ v3.63 HW363: the HUD box (Interface > HUD Width)
// The user (2026-11-29, aspect research question 5): "offer the 16:9 box, keep 4:3 as the default (SH4's HUD is sparse)".
// Plan, proof and the live checklist: staging/v363_feedback/w6_hud/PLAN.md. The pure math: hudbox_sim.h
// (test\hudbox_sim_test.c). Included by sh4windowmod.c inside the Menus43 section (after the sprite / flush trampolines,
// before SpriteDraw40), so everything here runs inside Menus43's own hooks: NO exe byte is patched.
//
// [Window] HudWidth = 4:3 (default: today exactly) / 16:9 / Full. In a shape wider than the box's, the HUD's side pieces
// move outward to the box's edges at their own size; the item belt, its cursor, the message box, the text, the quick
// save note and the subtitles are centred and stay; menus, memos, maps and every full-screen picture stay 4:3 (they are
// not HUD pieces). What moves (hudbox_sim.h, by return address, checked against the stock exe):
//   - the HP gauge's three sprites and the charge pie (0x50EC40 / 0x50EA60, the left): SpriteDraw40 / Flush move them;
//   - Room 302's eye icon (0x4F4B50, the left);
//   - Refined's companion curse ring (hudbars.inc, the right) and its small ring beside Playable Eileen's ring;
//   - Playable Eileen's health plus and curse ring: drawn in pixels through the export SH4WM_Scale2D, which answers S / B
//     while the game's HUD call runs (items.inc hkHudSparkle sets g_hwIn around `call 4F4A20`) and Playable Eileen's
//     [HUD] Aspect is Auto (a fixed Aspect would widen the plus by B: then it stays in the 4:3 middle, logged);
//   - the performance readout's "not over the health HUD" test (perfhud.inc) asks where the gauge / plus are now.
// Enemy health bars are drawn in the world (over each monster): not HUD pieces, unchanged. No look changes under any
// filter (the pieces move; nothing is drawn differently).
#include "hudbox_sim.h"

static int g_hudW = HW_DEF;          // [Window] HudWidth (HW_*)
static int g_hudWSnap = HW_DEF;      // as Options opened (the exit's No puts it back)
static int g_hudWUnsaved;            // the last change could not be written to SH4Refined.ini
static volatile LONG g_hwIn;         // 1 while the game's HUD call 0x4F4A20 runs (items.inc hkHudSparkle)
static int g_hwPeFollow = 1;         // Playable Eileen's plus / ring follow the box (its [HUD] Aspect is Auto)
static DWORD g_hwPeCheck;            // GetTickCount of the last look at Playable Eileen's ini
static int g_presHw = -1;            // the row on the Presentation origin page (3)
static volatile LONG g_hwQSet, g_hwQSize;

static void HwReadIni(void)  // Init (with the other [Window] keys)
{
    char buf[32];
    int known;
    IniStr("Window", "HudWidth", buf, sizeof buf);  // (a missing key is added as 4:3, logged; the fallback mode's copy too)
    g_hudW = HwParse(buf, &known);
    if (!known) Log("hud width: [Window] HudWidth=%s is not 4:3, 16:9 or Full: 4:3", buf);
    g_hudWSnap = g_hudW;
}
// the HUD can move at all: Menus43's sprite draw (the gauge, the eye) is hooked
static int HwAvail(void) { return g_spr40Tramp != NULL; }
static int HwMode(void) { return HwAvail() ? g_hudW : HW_43; }
static float HwS(void) { return g_haveConsts && g_scale2d > 1.001f ? g_scale2d : 1.0f; }

// ---------------------------------------------------------------- Playable Eileen's plus: only with its [HUD] Aspect=Auto
// Its plus is round at every squeeze only with Aspect=Auto (the size then does not depend on the export's S); a number (or
// Stock = 0.892857) would make it B times wider: then it keeps the 4:3 place (one line when that changes).
static void HwPeRefresh(void)
{
    char asp[32];
    const DWORD now = GetTickCount();
    int follow;
    static int s_said = -1;
    static volatile LONG s_q;
    if (g_hwPeCheck && now - g_hwPeCheck < 2000) return;
    g_hwPeCheck = now ? now : 1;
    asp[0] = 0;
    if (g_peIni[0]) GetPrivateProfileStringA("HUD", "Aspect", "Auto", asp, sizeof asp, g_peIni);
    // Auto (or empty, or a word Playable Eileen reads as Auto); Stock and any number are fixed
    follow = !asp[0] || !_strnicmp(asp, "Auto", 4) || (atof(asp) == 0.0 && _strnicmp(asp, "Stock", 5) != 0);
    g_hwPeFollow = follow;
    if (g_hudW != HW_43 && follow != s_said && GetModuleHandleA("dsound.dll") && LogQuota(&s_q, 20)) {
        Log("hud width: Playable Eileen's health plus and curse ring %s", follow ?
            "follow the HUD box (its [HUD] Aspect is Auto; SH4WM_Scale2D answers S / B inside the HUD call)" :
            "stay in the 4:3 middle: its [HUD] Aspect is a fixed number (only Auto keeps the plus round when it moves)");
        s_said = follow;
    }
}
// items.inc hkHudSparkle, right before `call 4F4A20` (game thread): the export's window opens
static void __cdecl HwHudBegin(void)
{
    if (g_hudW != HW_43) HwPeRefresh();
    InterlockedExchange(&g_hwIn, 1);
}
// SH4WM_Scale2D: the export's answer (S = the 2D squeeze now)
static float HwExportNow(float S)
{
    if (!g_hwIn || !g_hwPeFollow) return S;
    return HwExportS(HwMode(), S);
}
// the mode Playable Eileen's pieces follow (hudbars.inc places the small ring beside PE's ring with it)
static int HwPeMode(void) { return g_hwPeFollow ? HwMode() : HW_43; }

// ---------------------------------------------------------------- the moves (SpriteDraw40 / Flush, game thread)
static void HwSizeNote(const char *what, float dx)
{
    static int s_w, s_h, s_mode = -1;
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    if (w == s_w && h == s_h && g_hudW == s_mode) return;
    s_w = w, s_h = h, s_mode = g_hudW;
    if (LogQuota(&g_hwQSize, 200))
        Log("hud width: %dx%d (S %.3f): %s box (B %.3f): %s moves %.1f canvas units (%.0f px)", w, h, HwS(), kHwName[g_hudW],
            HwBoxB(g_hudW, HwS()), what, dx, dx * (float)w / (512.0f * HwS()));
}
// the canvas units this sprite moves (0 = not a HUD piece, or nothing to move)
static float HwSpriteDx(const BYTE *o, int type, DWORD site)
{
    const int side = HwSpriteSide(site);
    float dx;
    if (!side || !o || type != 2 || g_hudW == HW_43 || !g_haveConsts || !(g_scale2d > 1.001f)) return 0.0f;
    dx = HwSideDx(side, g_hudW, g_scale2d);
    if (*(const int *)0x137F980) dx *= 640.0f / CANVAS_W;  // (a 640 x 480 sprite: never seen for these, kept exact)
    if (dx != 0.0f) HwSizeNote(site == HW_RET_EYE_0 || site == HW_RET_EYE_1 || site == HW_RET_EYE_2 ? "Room 302's eye" : "the health gauge", dx);
    return dx;
}
// Flush, right before the original: the charge pie's batch (one fan) moves with the gauge; space 2 (the world) never
static void HwFlushMove(DWORD site, BYTE space)
{
    const int side = HwFlushSide(site);
    float dx;
    int b;
    if (!side || space > 1 || g_hudW == HW_43 || !g_haveConsts || !(g_scale2d > 1.001f)) return;
    dx = HwSideDx(side, g_hudW, g_scale2d) * (space == 1 ? 640.0f / CANVAS_W : 1.0f);
    if (dx == 0.0f) return;
    for (b = 0; b < BATCH_SLOTS; ++b) {
        DWORD n = BATCH_COUNT(b), i;
        float *v = (float *)BATCH_VERTS(b);
        if (!BATCH_USED(b) || !n || n > 10000) continue;
        for (i = 0; i < n; ++i, v += 7) v[0] += dx;
    }
    HwSizeNote("the charge pie", dx);
}

// ---------------------------------------------------------------- the row (Interface > HUD Width; Presentation origin page)
enum { HWM_L, HWM_V0, HWM_V1, HWM_V2, HWM_D0, HWM_D1, HWM_D2, HWM_GREY, HWM_N };  // MSG_V63 + 80 .. (BRIEF_COMMON: w6's ids 80 .. 95)
typedef char HwTextsFit[HWM_N <= 16 ? 1 : -1];
static BYTE g_txtHw[HWM_N][80];
static DWORD g_hwIds[HW_N];
static const BYTE *HwText(int id)  // MsgText: MSG_V63 + 80 .. 95
{
    const int i = id - (MSG_V63 + 80);
    return g_txtHw[i >= 0 && i < HWM_N ? i : HWM_GREY];
}
static int HwGrey(void) { return !HwAvail(); }
static int HwRowGrey(int page, int row) { return page == 3 && row >= 0 && row == g_presHw && HwGrey(); }  // OlGreyDrawn
static int HwValueIdGreyed(int id)  // RowValueC: the row's value ids while it is grey
{
    return g_presHw >= 0 && HwGrey() && id >= MSG_V63 + 80 + HWM_V0 && id <= MSG_V63 + 80 + HWM_V2;
}
static void HwSet(int v, const char *from)
{
    const int was = g_hudW;
    if (v < 0 || v >= HW_N) return;
    g_hudW = v;
    g_hudWUnsaved = 0;
    g_hwPeCheck = 0;  // (look at Playable Eileen's Aspect again at the next HUD frame)
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "HudWidth", kHwIni[v], g_iniPath)) {
        g_hudWUnsaved = 1;
        Log("hud width: HUD Width %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)",
            kHwName[v], kHwName[was], from, GetLastError());
    } else if (LogQuota(&g_hwQSet, 100)) {
        Log("hud width: HUD Width %s (was %s; %s)", kHwName[v], kHwName[was], from);
    }
}
static int __cdecl HwIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (HwGrey()) {
        ((Fn1)0x56CC40)(0x9C44);  // the buzzer: Menus43's sprite draw is not hooked (nothing could move)
        return 0;
    }
    v = StepValue(g_hudW, HW_N);  // the row's order is the enum's (4:3, 16:9, Full)
    if (v >= 0) HwSet(v, "Options");
    return 0;
}
static int __cdecl HwGet(void) { return g_hudW; }
static int __cdecl HwDesc(void) { return MSG_V63 + 80 + (HwGrey() ? HWM_GREY : HWM_D0 + g_hudW); }
static int HwFillRow(DWORD *t, int n)  // ApplyAspectMenu: the Presentation origin page's next row (the layout puts it on Interface)
{
    Encode(g_txtHw[HWM_L], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_L);
    Encode(g_txtHw[HWM_V0], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_V_4_3);
    Encode(g_txtHw[HWM_V1], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_V_16_9);
    Encode(g_txtHw[HWM_V2], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_V_FULL);
    Encode(g_txtHw[HWM_D0], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_VD_4_3);
    Encode(g_txtHw[HWM_D1], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_VD_16_9);
    Encode(g_txtHw[HWM_D2], sizeof g_txtHw[0], OLW_INTERFACE_HUD_WIDTH_VD_FULL);
    Encode(g_txtHw[HWM_GREY], sizeof g_txtHw[0], OLW_NA_SESSION);
    g_hwIds[HW_43] = MSG_V63 + 80 + HWM_V0;
    g_hwIds[HW_169] = MSG_V63 + 80 + HWM_V1;
    g_hwIds[HW_FULL] = MSG_V63 + 80 + HWM_V2;
    g_presHw = n;
    FillRow(t + 7 * n++, HwIn, HwGet, g_hwIds, HW_N, MSG_V63 + 80 + HWM_L, HwDesc);
    return n;
}
static void HwSnapshot(void) { g_hudWSnap = g_hudW; }                         // ResetPages
static int HwChanged(void) { return g_snapOn && g_hudW != g_hudWSnap; }       // PadChanged
static int HwRowChanged(int row)                                              // RowChangedDraw (Presentation origin rows); -1 = not ours
{
    if (row < 0 || row != g_presHw) return -1;
    return g_snapOn && g_hudW != g_hudWSnap;
}
static void HwDiscard(void)                                                   // DiscardOwn ("No")
{
    if (g_hudW != g_hudWSnap) HwSet(g_hudWSnap, "Options: No at the exit");
}
// ApplyMenus43's end: the start line (logcheck.py reads it)
static void HwStartLine(void)
{
    if (!HwAvail()) {
        Log("hud width: not available (Menus43's sprite draw 00565840 is not hooked: the HUD is drawn as the game does); "
            "[Window] HudWidth=%s", kHwIni[g_hudW]);
        return;
    }
    if (g_hudW == HW_43)
        Log("hud width: 4:3 ([Window] HudWidth=4:3): the HUD in the 4:3 middle, as before");
    else
        Log("hud width: %s ([Window] HudWidth=%s): the HUD's side pieces (the health gauge and charge, Room 302's eye, the "
            "curse rings, Playable Eileen's plus) at the edges of a centred %s; the item belt, the text and the subtitles stay "
            "centred; no exe byte (Menus43's sprite / flush hooks and the HUD call 004EFBFD)", kHwName[g_hudW], kHwIni[g_hudW],
            g_hudW == HW_FULL ? "box as wide as the screen" : "16:9 box");
}
