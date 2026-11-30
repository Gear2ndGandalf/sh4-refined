// ================================================================ v3.63.3 WP3633: the street's reach behind Room 302's window
// Spec: staging/v3633_feedback/USER_FEEDBACK_v3632.md QA 5 (the user: "the pan both right and left pan the street a little
// too far so we are seeing outside the level. The pan distance should match the 4:3 aspect"); w1_window/PLAN.md. The rules
// and the numbers are winreach_sim.h (test\wr3633_test.c).
//
// Cause: Stretch Panes (v3.63 WP363, winpanes.inc) puts the window's post at the screen's edge at every shape, so at a
// pan end the opening reaches as far out as the (Hor+) screen does, while the street behind it still turns the stock
// 47.5 deg per yaw unit: at 32:9 the street showed 93.6 deg off the window's axis where 4:3 shows 66.7 (pitch 0).
// v3.62's Full (the post drawn on beyond the frame) kept the 4:3 opening at the pan ends, so it never showed more.
//
// [Window] WindowViewReach = Match (hidden, the default): the street turns k * 47.5 deg at the pan ends, k the largest
// that keeps everything it shows within what 4:3 shows at its own pan ends (winreach_sim.h WrFreeK: 16:10 0.899, 16:9
// 0.837, 21:9 0.655, 32:9 0.389); the frame's pan stays the stock one (Stretch Panes unchanged: one post at each screen
// edge at the ends). A story look (0x54F2E0's flag, its fixed yaw / pitch and 0x54EBE0's fov) keeps its angle unless it
// would show more; then it is held at the nearest angle that does not (WrStoryAngle). Full = v3.63.2 (the stock turn).
// Site: 0x54BDAA `fld [edi]; fmul [5C5DB4]` (8 bytes, in 0x54BAE0 where the yaw becomes the street's angle; edi =
// &w->yaw on both paths: 0x54BBF5 the stick / mouse, 0x54BAFE the story look) becomes `call hkWrAngle; nop x3`; the
// angle is the game's own product whenever this is not armed (4:3, Menus43 off, Full, a guard, a fault): bit for bit.
// Installed only with the wide look-out at the stock pan (WindowViewPan Stretch or Full); with Full the rule gives k = 1
// (its drawn-on post keeps the 4:3 opening), so only Stretch turns less.
// Special filters: nothing is drawn; the street's camera turns less, the filters see it as they see the street today.
#include "winreach_sim.h"

static int g_wrMode = WR_REACH_MATCH;  // hidden [Window] WindowViewReach
static int g_wrOk;                     // 0x54BDAA goes through hkWrAngle
static int g_wrDead;                   // a fault inside: the stock turn for the rest of the session
static double g_wrRef[2];              // 4:3's reach, left / right (degrees off the window's axis)
static float g_wrKeyS = -1.0f;         // the shape and pan mode g_wrK was found for
static int g_wrKeyPan = -1;
static double g_wrK = 1.0, g_wrReach[2], g_wrReachStock[2];  // the free look's k; its reach and the stock turn's
static float g_wrStoryKey[4] = { -9.0f, -9.0f, -9.0f, -9.0f };  // yaw, pitch, fov, S of the story angle below
static int g_wrStoryPan = -1;
static float g_wrStoryAng;             // the story look's angle (radians)
static int g_wrStoryHeld;              // it differs from the stock product
static DWORD g_wrLast;                 // the last armed frame (a gap over 3 s = a new view: its line)
static const char *g_wrWhyLast;
static volatile LONG g_wrQView, g_wrQStory, g_wrQWhy;

static void WrRefused(const char *why)  // a line when the reason changes (bounded)
{
    if (why != g_wrWhyLast && LogQuota(&g_wrQWhy, 20))
        Log("widescreen: Room 302's window view: the street's reach not matched (%s): the stock turn for this frame", why);
    g_wrWhyLast = why;
}

static void WrFindK(float S)  // the free look's k at this shape and pan mode (once per change: about 2 ms)
{
    WrShape sh;
    sh.S = S, sh.E = g_wsPan == WS_PAN_STRETCH ? WpExtra(S) : 0.0, sh.op = WR_POST_OPAQUE, sh.t = tan(0.5 * (double)WR_FOV_FREE);
    g_wrK = WrFreeK(&sh, g_wrRef);
    g_wrReach[0] = WrSideReach(&sh, g_wrK, -1), g_wrReach[1] = WrSideReach(&sh, g_wrK, 1);
    g_wrReachStock[0] = WrSideReach(&sh, 1.0, -1), g_wrReachStock[1] = WrSideReach(&sh, 1.0, 1);
    g_wrKeyS = S, g_wrKeyPan = g_wsPan;
}

static float WrAngleNow(const float *yawp, float stock, DWORD now)
{
    const BYTE *const cam = *(const BYTE *const volatile *)0x12E4160;  // gDrawCamera.cur (+0x44 zoom; pausepic.inc)
    const float S = g_scale2d, yaw = yawp[0], pitch = yawp[1];        // edi = &w->yaw (+0x20), w->pitch at +0x24
    const int story = *(const volatile int *)0x10A5850 != 0;           // 0x54F2E0's flag (D_010A5850): a story look
    const float zoom = cam ? *(const float *)(cam + 0x44) : 0.0f;
    WrShape sh;
    if (!(zoom * S > 0.98f && zoom * S < 1.02f)) {  // the street is not Hor+ at this S (another mod's camera?)
        WrRefused("the camera's zoom is not 1 / S");
        return stock;
    }
    g_wrWhyLast = 0;
    if (!story) {
        if (S != g_wrKeyS || g_wsPan != g_wrKeyPan) WrFindK(S);
        if (now - g_wrLast > 3000 && LogQuota(&g_wrQView, 30))
            Log("widescreen: Room 302's window view at %dx%d: the street's reach matched to 4:3's ([Window] WindowViewReach=Match): "
                "it turns +-%.2f deg at the pan ends (k %.4f, stock 47.50), the frame's pan unchanged; the farthest street shown "
                "%.2f | %.2f deg off the window's axis (left | right; 4:3 %.2f | %.2f; the stock turn here %.2f | %.2f)",
                *(volatile int *)0x5D524C, *(volatile int *)0x5D5250, g_wrK * 47.5, g_wrK, g_wrReach[0], g_wrReach[1],
                g_wrRef[0], g_wrRef[1], g_wrReachStock[0], g_wrReachStock[1]);
        g_wrLast = now;
        return g_wrK >= 1.0 ? stock : (float)(g_wrK * (double)yaw * (double)WR_YAW_RAD);
    }
    {
        const float fov = ((float(__cdecl *)(void))0x54EBE0)();  // the story look's fov, degrees (0x54BFF1 reads it so)
        if (!(fov > 1.0f && fov < 170.0f)) {
            WrRefused("a story look's fov is not 1 .. 170 deg");
            return stock;
        }
        if (yaw != g_wrStoryKey[0] || pitch != g_wrStoryKey[1] || fov != g_wrStoryKey[2] || S != g_wrStoryKey[3] ||
            g_wsPan != g_wrStoryPan) {
            const double ang = (double)yaw * (double)WR_YAW_RAD;
            double a;
            sh.S = S, sh.E = g_wsPan == WS_PAN_STRETCH ? WpExtra(S) : 0.0, sh.op = WR_POST_OPAQUE;
            sh.t = tan(0.5 * (double)fov * (WR_PI / 180.0));
            a = WrStoryAngle(&sh, yaw, pitch, g_wrRef);
            g_wrStoryHeld = fabs(a - ang) > 1e-9;
            g_wrStoryAng = (float)a;
            g_wrStoryKey[0] = yaw, g_wrStoryKey[1] = pitch, g_wrStoryKey[2] = fov, g_wrStoryKey[3] = S, g_wrStoryPan = g_wsPan;
            if (LogQuota(&g_wrQStory, 20))
                Log("widescreen: Room 302's window view at %dx%d: a story look (yaw %.3f, pitch %.3f, fov %.0f deg): %s "
                    "(the farthest street shown %.2f | %.2f deg; 4:3's free look %.2f | %.2f)", *(volatile int *)0x5D524C,
                    *(volatile int *)0x5D5250, yaw, pitch, fov, g_wrStoryHeld ? "held so the street shows no farther than 4:3 "
                    "shows" : "its own angle (the street shows no farther than 4:3 shows)", WrReachAt(&sh, yaw, a, pitch, -1),
                    WrReachAt(&sh, yaw, a, pitch, 1), g_wrRef[0], g_wrRef[1]);
            if (g_wrStoryHeld && LogQuota(&g_wrQStory, 20))
                Log("widescreen: Room 302's window view: the story look turns the street %.2f deg (its own %.2f)",
                    a * (180.0 / WR_PI), ang * (180.0 / WR_PI));
        }
        g_wrLast = now;
        return g_wrStoryHeld ? g_wrStoryAng : stock;
    }
}

static float __cdecl WrStreetAngle(const float *yawp)  // hkWrAngle (the game thread): the street's turn, radians
{
    const float stock = yawp[0] * WR_YAW_RAD;  // the game's `fld [edi]; fmul [5C5DB4]` (one rounding of the exact product)
    float out = stock;
    if (g_wrMode != WR_REACH_MATCH || g_wrDead || !g_wsLookOk || !(g_scale2d > 1.001f) || !(g_scale2d < 16.0f) ||
        yawp[0] != yawp[0])
        return stock;
    __try {
        out = WrAngleNow(yawp, stock, GetTickCount());
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_wrDead = 1;
        out = stock;
        LogAnomaly("widescreen", "the window view's street reach faulted: the stock turn (WindowViewReach=Full's) for the session");
    }
    return out;
}

static __declspec(naked) void hkWrAngle(void)  // call from 0x54BDAA: edi = &w->yaw; returns the angle in st(0)
{
    __asm {
        push eax
        push ecx
        push edx
        push edi                  // &w->yaw (0x54BBF5 / 0x54BAFE: lea edi, [esi + 20h])
        call WrStreetAngle        // float in st(0), as `fld [edi]; fmul [5C5DB4]` leaves it
        add esp, 4
        pop edx
        pop ecx
        pop eax
        ret                       // to 0x54BDAF (3 nops), then 0x54BDB2 `add esp, 1Ch` .. `fstp [esp]` (the angle)
    }
}

static void WrReadIni(void)  // from WsInstall, right after WsReadIni
{
    char buf[48];
    int known;
    GetPrivateProfileStringA("Window", "WindowViewReach", "", buf, sizeof buf, g_iniPath);
    g_wrMode = WrReachParse(buf, &known);
    if (!known) Log("widescreen: [Window] WindowViewReach=%s is not Match or Full: Match", buf);
}

// From WsInstall, with the wide look-out on at the stock pan (WindowViewPan Stretch or Full): 0x54BDAA, all or nothing
static void WrInstall(void)
{
    static const Site kSite = { 0x54BDAA, { 0xD9, 0x07, 0xD8, 0x0D, 0xB4, 0x5D, 0x5C, 0x00 }, 8 };  // fld [edi]; fmul [5C5DB4]
    static const Site kRead[3] = {
        { 0x54F2E0, { 0xA1, 0x50, 0x58, 0x0A, 0x01, 0xC3 }, 6 },        // mov eax, [10A5850]; ret (the flag, read directly)
        { 0x54EBE0, { 0x56, 0x57, 0x33, 0xFF, 0xBE, 0x30, 0x94, 0x69, 0x00 }, 9 },  // the story look's fov (called)
        { 0x54C002, { 0x68, 0xDB, 0x0F, 0x49, 0x3F }, 5 },              // the free look's fov: push 45 deg (WR_FOV_FREE)
    };
    static const float kYawRad = WR_YAW_RAD;
    const DWORD va = 0x54BDAA;
    BYTE want[1][16], stock[1][16];
    const int len = 8;
    int i;
    if (g_wrMode == WR_REACH_FULL) {
        Log("widescreen: Room 302's window views: the street turns the stock +-47.5 deg at every shape ([Window] WindowViewReach=Full: "
            "v3.63.2; with Stretch panes the street shows farther than 4:3 at the pan ends); 0054BDAA left stock");
        return;
    }
    for (i = -1; i < 3; ++i) {
        const Site *s = i < 0 ? &kSite : &kRead[i];
        if (!SiteOk(s)) {
            const BYTE *p = (const BYTE *)(ULONG_PTR)s->va;
            Log("widescreen: unexpected bytes at %08lX (%02X %02X %02X %02X ...): the window view's street turns the stock +-47.5 deg "
                "(its reach is not matched to 4:3's)", s->va, p[0], p[1], p[2], p[3]);
            return;
        }
    }
    if (memcmp((const void *)0x5C5DB4, &kYawRad, 4)) {
        Log("widescreen: [005C5DB4] is not the stock 0.82903141 (47.5 deg per yaw unit): the window view's street turns as the "
            "game says (its reach is not matched to 4:3's)");
        return;
    }
    WrRef43(WR_POST_OPAQUE, g_wrRef);
    WsRel(want[0], 0xE8, va, hkWrAngle);
    want[0][5] = want[0][6] = want[0][7] = 0x90;
    memcpy(stock[0], kSite.stock, 8);
    g_wrOk = WsPokeAll(&va, want, (const BYTE(*)[16])stock, &len, 1, "window view reach");
    if (g_wrOk) {
        WrShape sh;
        double k[4];
        const float kS[4] = { 1.2f, 4.0f / 3.0f, 1.7777778f, 8.0f / 3.0f };
        sh.op = WR_POST_OPAQUE, sh.t = tan(0.5 * (double)WR_FOV_FREE);
        for (i = 0; i < 4; ++i) {
            sh.S = kS[i], sh.E = g_wsPan == WS_PAN_STRETCH ? WpExtra(kS[i]) : 0.0;
            k[i] = WrFreeK(&sh, g_wrRef);
        }
        Log("widescreen: Room 302's window views: the street's reach matched to 4:3's ([Window] WindowViewReach=Match): at the pan "
            "ends the street shows no farther than 4:3 shows (%.2f | %.2f deg off the window's axis, left | right, to the post's "
            "opaque edge); it turns +-%.1f deg at 16:10, +-%.1f 16:9, +-%.1f 21:9, +-%.1f 32:9 (stock 47.5), the frame's pan "
            "unchanged; a story look held inside it only if it would show more (0054BDAA hooked)",
            g_wrRef[0], g_wrRef[1], k[0] * 47.5, k[1] * 47.5, k[2] * 47.5, k[3] * 47.5);
    }
}
