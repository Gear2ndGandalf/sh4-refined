// ================================================================ v3.69 DF369: the pacing diagnostic (R4 F1, no present change)
// The user's "60 is not smooth on 180 Hz": at 60 each picture should stay 3 refreshes. The game's own busy-wait is not tied to the
// vblank, so the Present time drifts with the work (a p99 of 1 - 3 ms); near a vblank edge a picture can get 2 or 4 refreshes.
// The log could not show it. At the finished frame (0x55AC29's hook, right before EndScene and Present) the refresh index is read
// from DWM (DwmGetCompositionTimingInfo) and the difference to the last picture is counted: the room line (Log Detail 2) says
// how the room's pictures were spread, and at Log Detail >= 3 a line a second does. Nothing is written to the game or the device.
// Hidden [Log] PaceDiag=0 turns it off. Included after perfhud.inc (reads InFront, g_rateNow, g_logLevel).
#include "pacediag_sim.h"
#include <dwmapi.h>

typedef HRESULT(WINAPI *PdDwm_t)(HWND, DWM_TIMING_INFO *);
static PdDwm_t g_pdDwm;
static int g_pdTried, g_pdOn = 1, g_pdBad;
static long long g_pdPrevIdx, g_pdPrevT;
static PdHist g_pdSec, g_pdRoom;
static DWORD g_pdRoomKey = 0xFFFFFFFFu, g_pdNextSec;
static LARGE_INTEGER g_pdQf;
static long long g_pdPeriodNs;  // the refresh period (ns), for the line

static void PdRoomLine(DWORD key)
{
    char t[256];
    static volatile LONG s_q;
    if (g_pdRoom.pics < 60 || !LogQuota(&s_q, 300)) return;
    PdHistText(&g_pdRoom, t, sizeof t);
    LogV("pacing: stage %lX room %lX at %d fps on a %.1f Hz display: %s", key >> 16, key & 0xFFFF, *(volatile int *)0x5D5248,
         g_pdPeriodNs > 0 ? 1.0e9 / (double)g_pdPeriodNs : 0.0, t);
}
// FxAfterPost (screenfx.inc), once a frame, before the frame counter moves on
static void PaceDiagFrame(void)
{
    DWM_TIMING_INFO ti;
    LARGE_INTEGER now;
    long long idx, d;
    DWORD key;
    if (!g_pdOn || g_pdBad || g_logLevel < 2) return;
    if (!g_pdTried) {
        HMODULE m = LoadLibraryA("dwmapi.dll");
        g_pdTried = 1;
        g_pdDwm = m ? (PdDwm_t)GetProcAddress(m, "DwmGetCompositionTimingInfo") : NULL;
        g_pdOn = GetPrivateProfileIntA("Log", "PaceDiag", 1, g_iniPath) != 0;
        QueryPerformanceFrequency(&g_pdQf);
        Log("pacing: diagnostic %s (v3.69: the refreshes each picture stays on screen, from DWM's timing; the room line at Log Detail 2, "
            "a line a second at 3; no present change; [Log] PaceDiag=0 turns it off)", g_pdOn && g_pdDwm ? "on" : "off");
        if (!g_pdOn || !g_pdDwm) {
            g_pdBad = 1;
            return;
        }
    }
    if (!g_pdQf.QuadPart) return;
    key = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    if (key != g_pdRoomKey) {
        PdRoomLine(g_pdRoomKey);
        PdHistReset(&g_pdRoom);
        g_pdRoomKey = key;
        g_pdPrevIdx = 0;
    }
    if (!InFront() || *(volatile int *)0x1236D4C != 6 || *(volatile int *)0xFD5C20 != 0 || *(volatile int *)0x12E3E2C != 0) {
        g_pdPrevIdx = 0;  // (not play: a pause, a menu, a movie: no picture cadence to judge)
        return;
    }
    memset(&ti, 0, sizeof ti);
    ti.cbSize = sizeof ti;
    QueryPerformanceCounter(&now);
    __try {
        if (FAILED(g_pdDwm(NULL, &ti))) {
            g_pdBad = 1;
            Log("pacing: DwmGetCompositionTimingInfo failed: the diagnostic is off for this session");
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_pdBad = 1;
        return;
    }
    idx = PdRefreshAt((long long)now.QuadPart, (long long)ti.qpcVBlank, (long long)ti.qpcRefreshPeriod, (long long)ti.cRefresh);
    g_pdPeriodNs = ti.qpcRefreshPeriod > 0 ? (long long)((double)ti.qpcRefreshPeriod * 1.0e9 / (double)g_pdQf.QuadPart) : 0;
    d = idx - g_pdPrevIdx;
    if (g_pdPrevIdx && idx) {
        PdHistAdd(&g_pdRoom, d);
        PdHistAdd(&g_pdSec, d);
    }
    g_pdPrevIdx = idx;
    if (g_logLevel >= 3 && (LONG)(GetTickCount() - g_pdNextSec) >= 0) {
        g_pdNextSec = GetTickCount() + 1000;
        if (g_pdSec.pics) {
            char t[256];
            PdHistText(&g_pdSec, t, sizeof t);
            LogT("pacing: %d fps, %.1f Hz: %s", *(volatile int *)0x5D5248, g_pdPeriodNs > 0 ? 1.0e9 / (double)g_pdPeriodNs : 0.0, t);
        }
        PdHistReset(&g_pdSec);
    }
}
