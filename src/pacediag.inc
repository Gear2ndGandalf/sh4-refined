// ================================================================ v3.70 P5: the pacing diagnostic (replaces v3.69 DF369) and Frame Pacing Even
// R2_PACING.md sections 1 and 5. v3.69's line mixed two units (DWM's composition counter + whole refresh periods) and read the
// desktop's primary monitor; it could not tell held pictures or VRR. Now, for the GAME's monitor (the one its window is on):
//  - QueryDisplayConfig: the exact refresh (vSyncFreq), the vertical total and active lines (fallback: the integer Hz of
//    EnumDisplaySettings, no scanline);
//  - gdi32!D3DKMTGetScanLine at each Present (D3DKMTOpenAdapterFromGdiDisplayName of the same \\.\DISPLAYn; both looked up
//    with GetProcAddress, a failure turns the scanline parts off with one line): the refreshes each picture stayed (est.:
//    a 0.5 ms GPU tail is assumed), the share of Presents under 1 ms before a latch (edge) and in the vblank, the present
//    gaps against the step (unit-free; what a VRR panel shows), and a VRR / fixed / unknown verdict.
// The diagnostic reads only (the room line at Log Detail 2, a line a second at 3; hidden [Log] PaceDiag=0 turns it off).
// Frame Pacing Even ([Window] FramePacing=1; Options > Display > Frame Pacing; default Off in v3.70): at this same call
// (FxAfterPost 0x55AC29, before the fade quad's EndScene 0x55ADC5 and Present 0x55ADDB; no new patch) the frame is held to a
// constant offset after its deadline (pacing_sim.h FpcPaceFrame), and on a fixed panel whose refresh is a whole multiple of
// the rate the game's next deadline [0xECB330] is moved by at most 50 us a frame so the Present keeps one phase. Only in
// play (mode 6, no menu, no pause, no cut-scene phase), in front, FrameMode 0, above 30 fps, QPC timing, no frame skip, the
// step = QPF / rate; never longer than a refresh or past half a step; a late frame is not held (fail open). Included after
// perfhud.inc (reads InFront, g_logLevel); PaceDiagFrame is FxAfterPost's last call; the row's functions are layout.inc's.
#include "pacing_sim.h"

// ---- the display
typedef LONG(APIENTRY *FpcKmtOpen_t)(void *);
typedef LONG(APIENTRY *FpcKmtScan_t)(void *);
typedef LONG(APIENTRY *FpcKmtClose_t)(void *);
typedef struct { WCHAR DeviceName[32]; UINT hAdapter; LUID AdapterLuid; UINT VidPnSourceId; } FpcKmtOpenArg;  // D3DKMT_OPENADAPTERFROMGDIDISPLAYNAME
typedef struct { UINT hAdapter; UINT VidPnSourceId; BOOLEAN InVerticalBlank; UINT ScanLine; } FpcKmtScanArg;   // D3DKMT_GETSCANLINE
typedef LONG(WINAPI *FpcQdcSizes_t)(UINT32, UINT32 *, UINT32 *);
typedef LONG(WINAPI *FpcQdc_t)(UINT32, UINT32 *, DISPLAYCONFIG_PATH_INFO *, UINT32 *, DISPLAYCONFIG_MODE_INFO *, DISPLAYCONFIG_TOPOLOGY_ID *);
typedef LONG(WINAPI *FpcQdcInfo_t)(DISPLAYCONFIG_DEVICE_INFO_HEADER *);
static struct {
    char name[32];       // \\.\DISPLAYn
    HMONITOR mon;
    double hz;           // exact (QueryDisplayConfig) or whole (EnumDisplaySettings); 0 = unknown
    int exact, total, active;
    UINT hAdapter, srcId;
    int scanOk;          // the scanline works on this monitor
    int opened;          // v3.70 Codex FP370-001: hAdapter is an open adapter (scanOk turns 0 after failed reads; the handle stays to close)
} g_fpcDisp;
static FpcKmtOpen_t g_fpcKOpen;
static FpcKmtScan_t g_fpcKScan;
static FpcKmtClose_t g_fpcKClose;
static volatile LONG g_fpcDispDirty = 1;  // FpsCapRefresh (monitor / V-Sync / WM_DISPLAYCHANGE): read again at the next frame
static int g_fpcScanFails, g_fpcScanOffSaid;
static void FpcDisplayDirty(void) { InterlockedExchange(&g_fpcDispDirty, 1); }

static void FpcDisplayRead(void)  // game thread, at the first frame and after a change
{
    MONITORINFOEXA mi;
    HMONITOR m = g_hwnd ? MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST) : NULL;
    const HMODULE u = GetModuleHandleA("user32.dll"), g = LoadLibraryA("gdi32.dll");
    const FpcQdcSizes_t sizes = u ? (FpcQdcSizes_t)GetProcAddress(u, "GetDisplayConfigBufferSizes") : NULL;
    const FpcQdc_t qdc = u ? (FpcQdc_t)GetProcAddress(u, "QueryDisplayConfig") : NULL;
    const FpcQdcInfo_t info = u ? (FpcQdcInfo_t)GetProcAddress(u, "DisplayConfigGetDeviceInfo") : NULL;
    WCHAR wname[32];
    const char *why = "";
    memset(&mi, 0, sizeof mi);
    mi.cbSize = sizeof mi;
    if (!m || !GetMonitorInfoA(m, (MONITORINFO *)&mi)) MonGet((int)g_monSel, &mi), m = NULL;
    if (g_fpcDisp.opened && g_fpcKClose) {  // v3.70 Codex FP370-001: was scanOk: three failed reads cleared it and the handle leaked on the next reread
        UINT h = g_fpcDisp.hAdapter;
        g_fpcKClose(&h);  // D3DKMT_CLOSEADAPTER { hAdapter }
    }
    memset(&g_fpcDisp, 0, sizeof g_fpcDisp);
    strncpy_s(g_fpcDisp.name, sizeof g_fpcDisp.name, mi.szDevice, _TRUNCATE);
    g_fpcDisp.mon = m;
    MultiByteToWideChar(CP_ACP, 0, g_fpcDisp.name, -1, wname, 32);
    if (sizes && qdc && info) {
        UINT32 np = 0, nm = 0, i;
        DISPLAYCONFIG_PATH_INFO *pa = NULL;
        DISPLAYCONFIG_MODE_INFO *mo = NULL;
        if (sizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) == ERROR_SUCCESS && np && nm && np < 256 && nm < 512) {
            pa = (DISPLAYCONFIG_PATH_INFO *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, np * sizeof *pa);
            mo = (DISPLAYCONFIG_MODE_INFO *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, nm * sizeof *mo);
        }
        if (pa && mo && qdc(QDC_ONLY_ACTIVE_PATHS, &np, pa, &nm, mo, NULL) == ERROR_SUCCESS) {
            for (i = 0; i < np; ++i) {
                DISPLAYCONFIG_SOURCE_DEVICE_NAME sn;
                const UINT32 ti = pa[i].targetInfo.modeInfoIdx;
                memset(&sn, 0, sizeof sn);
                sn.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sn.header.size = sizeof sn;
                sn.header.adapterId = pa[i].sourceInfo.adapterId, sn.header.id = pa[i].sourceInfo.id;
                if (info(&sn.header) != ERROR_SUCCESS || _wcsicmp(sn.viewGdiDeviceName, wname)) continue;
                if (ti < nm && mo[ti].infoType == DISPLAYCONFIG_MODE_INFO_TYPE_TARGET) {
                    const DISPLAYCONFIG_VIDEO_SIGNAL_INFO *v = &mo[ti].targetMode.targetVideoSignalInfo;
                    if (v->vSyncFreq.Denominator && v->vSyncFreq.Numerator) {
                        g_fpcDisp.hz = (double)v->vSyncFreq.Numerator / (double)v->vSyncFreq.Denominator;
                        g_fpcDisp.exact = 1;
                    }
                    g_fpcDisp.total = (int)v->totalSize.cy, g_fpcDisp.active = (int)v->activeSize.cy;
                }
                break;
            }
            if (i == np) why = "the monitor is not in QueryDisplayConfig's paths";
        } else
            why = "QueryDisplayConfig failed";
        if (pa) HeapFree(GetProcessHeap(), 0, pa);
        if (mo) HeapFree(GetProcessHeap(), 0, mo);
    } else
        why = "no QueryDisplayConfig";
    if (!g_fpcDisp.exact) g_fpcDisp.hz = (double)MonitorRefresh();
    if (g && !g_fpcKOpen) {
        g_fpcKOpen = (FpcKmtOpen_t)GetProcAddress(g, "D3DKMTOpenAdapterFromGdiDisplayName");
        g_fpcKScan = (FpcKmtScan_t)GetProcAddress(g, "D3DKMTGetScanLine");
        g_fpcKClose = (FpcKmtClose_t)GetProcAddress(g, "D3DKMTCloseAdapter");
    }
    if (g_fpcKOpen && g_fpcKScan && g_fpcDisp.exact && g_fpcDisp.total > g_fpcDisp.active && g_fpcDisp.active > 0) {
        FpcKmtOpenArg o;
        memset(&o, 0, sizeof o);
        memcpy(o.DeviceName, wname, sizeof o.DeviceName);
        __try {
            if (g_fpcKOpen(&o) >= 0) g_fpcDisp.hAdapter = o.hAdapter, g_fpcDisp.srcId = o.VidPnSourceId, g_fpcDisp.scanOk = 1, g_fpcDisp.opened = 1;
            else why = "D3DKMTOpenAdapterFromGdiDisplayName failed";
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            why = "D3DKMTOpenAdapterFromGdiDisplayName faulted";
        }
    } else if (!*why)
        why = !g_fpcKOpen || !g_fpcKScan ? "no D3DKMTGetScanLine in gdi32" : "no line counts";
    g_fpcScanFails = 0, g_fpcScanOffSaid = 0;
    Log("pacing: display %s %.3f Hz (%s), %d of %d lines active: scanline %s%s%s", g_fpcDisp.name[0] ? g_fpcDisp.name : "?", g_fpcDisp.hz,
        g_fpcDisp.exact ? "QueryDisplayConfig" : "whole Hz", g_fpcDisp.active, g_fpcDisp.total, g_fpcDisp.scanOk ? "on" : "off",
        *why ? ": " : "", why);
}
// one scanline read (1 = *inVb / *s valid); three failures in a row turn it off for this monitor (one line)
static int FpcScan(int *inVb, int *s)
{
    FpcKmtScanArg a;
    LONG st = -1;
    if (!g_fpcDisp.scanOk) return 0;
    memset(&a, 0, sizeof a);
    a.hAdapter = g_fpcDisp.hAdapter, a.VidPnSourceId = g_fpcDisp.srcId;
    __try {
        st = g_fpcKScan(&a);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        st = -1;
    }
    if (st < 0) {
        if (++g_fpcScanFails >= 3) {
            g_fpcDisp.scanOk = 0;
            if (!g_fpcScanOffSaid) g_fpcScanOffSaid = 1, Log("pacing: D3DKMTGetScanLine failed 3 times (status %08lX): the scanline parts are off "
                                                           "until the display changes (the present gaps stay)", (DWORD)st);
        }
        return 0;
    }
    g_fpcScanFails = 0;
    *inVb = a.InVerticalBlank != 0, *s = (int)a.ScanLine;
    return 1;
}

// ---- the settings
static int g_fpcIniRead, g_fpcDiagOn = 1, g_fpcBad;
static volatile LONG g_fpcMode;  // [Window] FramePacing: 0 Off, 1 Even
static int g_fpcSnap, g_fpcUnsaved;
static FpcPacer g_fpcPacer;
static int FpcParse(const char *s, int *known)  // "0" / "Off" / empty = Off, "1" / "Even" / "On" = Even; else Off, *known = 0
{
    *known = 1;
    while (*s == ' ' || *s == '\t') ++s;
    if (!*s || !_stricmp(s, "0") || !_stricmp(s, "off")) return 0;
    if (!_stricmp(s, "1") || !_stricmp(s, "even") || !_stricmp(s, "on")) return 1;
    *known = 0;
    return 0;
}
static void FpcIniOnce(void)
{
    char buf[32];
    int known;
    if (g_fpcIniRead) return;
    g_fpcIniRead = 1;
    g_fpcDiagOn = GetPrivateProfileIntA("Log", "PaceDiag", 1, g_iniPath) != 0;
    GetPrivateProfileStringA("Window", "FramePacing", "0", buf, sizeof buf, g_iniPath);
    g_fpcMode = FpcParse(buf, &known);
    if (!known) Log("pacing: [Window] FramePacing=%s is not 0 / Off or 1 / Even: Off", buf);
    g_fpcSnap = g_fpcMode;
    GetPrivateProfileStringA("Window", "PacingPhaseMs", "3.0", buf, sizeof buf, g_iniPath);
    FpcPacerInit(&g_fpcPacer, atof(buf),
                GetPrivateProfileIntA("Window", "PacingNudgeUs", 50, g_iniPath) / 1000.0,
                GetPrivateProfileIntA("Window", "PacingMarginUs", 250, g_iniPath) / 1000.0,
                GetPrivateProfileIntA("Window", "PacingLock", 1, g_iniPath) != 0);
    if (g_fpcPacer.phaseMs < 0.5 || g_fpcPacer.phaseMs > 10.0) g_fpcPacer.phaseMs = 3.0;
    if (g_fpcPacer.nudgeMs < 0.0 || g_fpcPacer.nudgeMs > 0.2) g_fpcPacer.nudgeMs = 0.05;
    if (g_fpcPacer.marginMs < 0.0 || g_fpcPacer.marginMs > 2.0) g_fpcPacer.marginMs = 0.25;
    Log("pacing: diagnostic %s (v3.70: the game's monitor, its scanline at each Present; the room line at Log Detail 2, a line a "
        "second at 3; [Log] PaceDiag=0 turns it off); Frame Pacing %s ([Window] FramePacing; phase %.1f ms, nudge %.0f us, margin "
        "%.0f us, lock %d)", g_fpcDiagOn ? "on" : "off", g_fpcMode ? "Even" : "Off", g_fpcPacer.phaseMs, g_fpcPacer.nudgeMs * 1000.0,
        g_fpcPacer.marginMs * 1000.0, g_fpcPacer.lockOn);
}

// ---- the frame
static FpcStats g_fpcSec, g_fpcRoom;
static FpcTrack g_fpcTrack, g_fpcTrackSec;  // the room's (also the lock's anchor), the second's
static unsigned g_fpcClsN, g_fpcClsVb;  // the verdict's samples (since the last display / rate change)
static int g_fpcVerdict = -1, g_fpcRate, g_fpcFront, g_fpcResync = 1, g_fpcEvenSaid, g_fpcLockSaid;
static DWORD g_fpcRoomKey = 0xFFFFFFFFu, g_fpcNextSec, g_fpcNextMon, g_fpcEvenT0;
static LARGE_INTEGER g_fpcQf, g_fpcQ0;
static double FpcMs(LONGLONG q) { return (double)(q - g_fpcQ0.QuadPart) * 1000.0 / (double)g_fpcQf.QuadPart; }

static void FpcRoomLine(DWORD key)
{
    char t[256];
    static volatile LONG s_q;
    if (g_fpcRoom.pics < 60 || !g_fpcDiagOn || g_logLevel < 2 || !LogQuota(&s_q, 300)) return;
    FpcStatsText(&g_fpcRoom, g_fpcVerdict, g_fpcRate > 0 ? 1000.0 / g_fpcRate : 0.0, t, sizeof t);
    LogV("pacing: stage %lX room %lX at %d fps on %.3f Hz %s: %s", key >> 16, key & 0xFFFF, g_fpcRate, g_fpcDisp.hz,
         kFpcVerdict[g_fpcVerdict >= 0 ? g_fpcVerdict : 0], t);
}
// play only: mode 6, in front, no in-game menu / pause picture / cut-scene phase (the diagnostic's v3.69 gate)
static int FpcPlay(void)
{
    return InFront() && *(volatile int *)0x1236D4C == 6 && (*(volatile int *)0xFD5C20 == 0 || MfLive()) && *(volatile int *)0x12E3E2C == 0;  // v3.87 M2: the living picture is paced as play
}
static void PaceDiagFrame(void)  // FxAfterPost (screenfx.inc), once a frame, its last call
{
    LARGE_INTEGER q;
    DWORD key;
    int rate, play, inVb = 0, s = 0, scan = 0;
    double now, step;
    FpcIniOnce();
    if (g_fpcBad || (!g_fpcDiagOn && !g_fpcMode)) return;
    if (!g_fpcQf.QuadPart) {
        QueryPerformanceFrequency(&g_fpcQf);
        QueryPerformanceCounter(&g_fpcQ0);
        if (!g_fpcQf.QuadPart) {
            g_fpcBad = 1;
            return;
        }
    }
    key = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    rate = *(volatile int *)0x5D5248;
    if (key != g_fpcRoomKey || rate != g_fpcRate) {
        FpcRoomLine(g_fpcRoomKey);
        FpcStatsReset(&g_fpcRoom);
        FpcTrackReset(&g_fpcTrack, 1), FpcTrackReset(&g_fpcTrackSec, 1);
        if (rate != g_fpcRate) g_fpcClsN = g_fpcClsVb = 0, g_fpcVerdict = -1;
        g_fpcRoomKey = key, g_fpcRate = rate, g_fpcResync = 1;
    }
    play = FpcPlay();
    if (play != g_fpcFront) g_fpcFront = play, g_fpcResync = 1;
    if (!play) {
        FpcTrackReset(&g_fpcTrack, 1), FpcTrackReset(&g_fpcTrackSec, 1);
        return;
    }
    QueryPerformanceCounter(&q);
    if ((LONG)(GetTickCount() - g_fpcNextMon) >= 0) {  // the window moved to another monitor?
        g_fpcNextMon = GetTickCount() + 1000;
        if (g_hwnd && MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST) != g_fpcDisp.mon) FpcDisplayDirty();
    }
    if (InterlockedExchange(&g_fpcDispDirty, 0)) {
        __try {
            FpcDisplayRead();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            memset(&g_fpcDisp, 0, sizeof g_fpcDisp);
            Log("pacing: reading the display faulted: no refresh known, Frame Pacing holds nothing");
        }
        g_fpcClsN = g_fpcClsVb = 0, g_fpcVerdict = -1, g_fpcResync = 1;
        FpcTrackReset(&g_fpcTrack, 0), FpcTrackReset(&g_fpcTrackSec, 0);
        QueryPerformanceCounter(&q);
    }
    now = FpcMs(q.QuadPart);
    step = rate > 0 ? 1000.0 / rate : 0.0;
    if (g_fpcMode) {  // Frame Pacing Even
        const DWORD qstep = *(volatile DWORD *)0x610DDC;
        const LONGLONG want = rate > 0 ? g_fpcQf.QuadPart / rate : 0;
        const int ok = !g_frameMode && rate > 30 && *(volatile int *)0xECB328 != 0 && *(volatile int *)0xECB218 == 0 && want > 0 &&
                       (LONGLONG)qstep >= want - 1 && (LONGLONG)qstep <= want + 1;
        if (!ok) g_fpcResync = 1;
        else {
            const LONGLONG Dq = *(volatile LONGLONG *)0xECB330;
            const double P = g_fpcDisp.hz > 1.0 ? 1000.0 / g_fpcDisp.hz : 0.0;
            const int whole = FpcWhole((double)rate, g_fpcDisp.hz);
            const int lockOk = whole > 0 && g_fpcDisp.scanOk && FpcLockOk(g_fpcClsN, g_fpcClsVb, (double)rate, g_fpcDisp.hz) &&
                                 FpcLockDriftOk((double)rate, g_fpcDisp.hz, g_fpcPacer.nudgeMs);  // v3.70 fix 2 (FP370-003)
            FpcOut o;
            if (g_fpcResync) {
                FpcPacerResync(&g_fpcPacer, now);
                g_fpcResync = 0, g_fpcLockSaid = 0, g_fpcEvenT0 = GetTickCount();
            }
            o = FpcPaceFrame(&g_fpcPacer, now, FpcMs(Dq), step, (double)rate, P, lockOk, g_fpcTrack.anchorOk, g_fpcTrack.anchor);
            if (o.holdTo > 0.0) {
                const LONGLONG until = g_fpcQ0.QuadPart + (LONGLONG)(o.holdTo * (double)g_fpcQf.QuadPart / 1000.0);
                LARGE_INTEGER c;
                do {
                    YieldProcessor();
                    QueryPerformanceCounter(&c);
                } while (c.QuadPart < until);  // the same busy-wait the game's own limiter does; at most a refresh (FpcPaceFrame)
                ++g_fpcRoom.spins, ++g_fpcSec.spins;
                g_fpcRoom.spinMs += o.holdTo - now, g_fpcSec.spinMs += o.holdTo - now;
                q = c;
            }
            if (o.nudge != 0.0) {
                const LONGLONG nq = (LONGLONG)(o.nudge * (double)g_fpcQf.QuadPart / 1000.0);
                if (*(volatile LONGLONG *)0xECB330 == Dq) *(volatile LONGLONG *)0xECB330 = Dq - nq;  // the next deadline = this - nudge + step
            }
            if (!o.grace) {
                ++g_fpcRoom.evenOn, ++g_fpcSec.evenOn;
                if (o.locked) ++g_fpcRoom.locked, ++g_fpcSec.locked;
            }
            if (o.late) ++g_fpcRoom.late, ++g_fpcSec.late;
            if (!g_fpcEvenSaid) {
                g_fpcEvenSaid = 1;
                Log("pacing: Frame Pacing Even: %d fps on %.3f Hz, %s", rate, g_fpcDisp.hz, !whole ? "not a whole ratio: offset only (as even as "
                    "the gaps can be; VRR or a rate that divides the refresh is even)" : !g_fpcDisp.scanOk ? "no scanline: offset only" :
                    "a whole ratio: the offset and the phase lock (once the panel reads as fixed)");
            }
            if (o.locked && !g_fpcLockSaid) {
                static volatile LONG s_ql;
                g_fpcLockSaid = 1;
                if (LogQuota(&s_ql, 40))
                    LogV("pacing: Frame Pacing Even: %d fps on %.3f Hz, %d refreshes a picture: locked after %.1f s (offset %.2f ms, nudge "
                         "%.0f us a frame)", rate, g_fpcDisp.hz, whole, (GetTickCount() - g_fpcEvenT0) / 1000.0, o.O, o.nudge * 1000.0);
            }
        }
    }
    // the picture's moment (after any hold): its scanline (also for the lock's anchor) and the statistics
    scan = FpcScan(&inVb, &s);
    if (scan) ++g_fpcClsN, g_fpcClsVb += (unsigned)inVb;
    {
        const double P = g_fpcDisp.hz > 1.0 ? 1000.0 / g_fpcDisp.hz : 0.0;
        const double t = FpcMs(q.QuadPart);
        static FpcStats junk;  // (the lock's anchor without the diagnostic: its counts are not read)
        const int diag = g_fpcDiagOn && g_logLevel >= 2;
        FpcSample(diag ? &g_fpcRoom : &junk, &g_fpcTrack, t, step, scan, inVb, s, g_fpcDisp.active, g_fpcDisp.total, P, 0.5);
        if (diag && g_logLevel >= 3)  // the second's line: its own track over the same pictures
            FpcSample(&g_fpcSec, &g_fpcTrackSec, t, step, scan, inVb, s, g_fpcDisp.active, g_fpcDisp.total, P, 0.5);
    }
    if (g_fpcClsN >= FPC_CLS_MIN || (g_fpcDisp.hz > 0.0 && rate > 0.8 * g_fpcDisp.hz)) {
        const int v = FpcClassify(g_fpcClsN, g_fpcClsVb, (double)rate, g_fpcDisp.hz);
        if (v != g_fpcVerdict) {
            static volatile LONG s_qv;
            g_fpcVerdict = v;
            if (g_fpcDiagOn && LogQuota(&s_qv, 40))
                Log("pacing: display %s %.3f Hz, %d lines: %s (in vblank at %.0f %% of %u presents at %d fps)", g_fpcDisp.name, g_fpcDisp.hz,
                    g_fpcDisp.total, v == FPCV_VRR ? "VRR active" : v == FPCV_FIXED ? "fixed refresh" : v == FPCV_ATMAX ? "the rate is at the "
                    "refresh (behaves as fixed)" : "not clear (neither VRR nor fixed)", g_fpcClsN ? 100.0 * g_fpcClsVb / g_fpcClsN : 0.0,
                    g_fpcClsN, rate);
        }
    }
    if (g_fpcDiagOn && g_logLevel >= 3 && (LONG)(GetTickCount() - g_fpcNextSec) >= 0) {
        g_fpcNextSec = GetTickCount() + 1000;
        if (g_fpcSec.pics) {
            char t[256];
            FpcStatsText(&g_fpcSec, g_fpcVerdict, step, t, sizeof t);
            LogT("pacing: %d fps, %.3f Hz: %s", rate, g_fpcDisp.hz, t);
        }
        FpcStatsReset(&g_fpcSec);
    }
}

// ---- Options > Display > Frame Pacing (Off / Even; live, no restart). Texts MSG_V66 + 152 .. 154 (v3.70 P5's block 152 .. 159 of
// X-PK's reserved 128 .. 159, free in v3.69.1: MsgText gave V365_BLANK_TEXT there): 152 Off, 153 Even, 154 the line FpcRowDesc
// rewrites per value. Words: layout_data.py (DRAFT until the Options Layout session's words).
#define FPC_ID0 (MSG_V66 + 152)
enum { FPCM_V0, FPCM_V1, FPCM_D, FPCM_GREY, FPCM_N };  // v3.70 fix 2 (audit D7): FPCM_GREY = the grey reason (look.inc LK65_PACING)
typedef char FpcTextsFit[FPCM_N <= 8 && MSG_V66 + 160 <= MSG_END ? 1 : -1];
static BYTE g_txtFpc[FPCM_N][64];
static DWORD g_fpcIds[2];
static const BYTE *FpcText(int id)  // MsgText: MSG_V66 + 152 .. 159
{
    const int i = id - FPC_ID0;
    return g_txtFpc[i >= 0 && i < FPCM_N ? i : FPCM_D];
}
static void FpcTexts(void)  // Init (FpcInstall)
{
    Encode(g_txtFpc[FPCM_V0], sizeof g_txtFpc[0], OLW_DISPLAY_FRAME_PACING_V_OFF);
    Encode(g_txtFpc[FPCM_V1], sizeof g_txtFpc[0], OLW_DISPLAY_FRAME_PACING_V_EVEN);
    Encode(g_txtFpc[FPCM_D], sizeof g_txtFpc[0], OLW_DISPLAY_FRAME_PACING_VD_OFF);
    Encode(g_txtFpc[FPCM_GREY], sizeof g_txtFpc[0], OLW_DISPLAY_FRAME_PACING_GREY);
    g_fpcIds[0] = FPC_ID0 + FPCM_V0, g_fpcIds[1] = FPC_ID0 + FPCM_V1;
}
static void FpcInstall(void)  // Init, with the other rows' texts
{
    FpcIniOnce();
    FpcTexts();
}
static void FpcSet(int mode, const char *from)
{
    const int was = (int)g_fpcMode;
    InterlockedExchange(&g_fpcMode, mode);
    g_fpcResync = 1, g_fpcEvenSaid = 0, g_fpcUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "FramePacing", mode ? "1" : "0", g_iniPath)) {
        g_fpcUnsaved = 1;
        Log("pacing: Frame Pacing %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)", mode ? "Even" : "Off",
            was ? "Even" : "Off", from, GetLastError());
    } else {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 100))
            Log("pacing: Frame Pacing %s (was %s; %s)%s", mode ? "Even" : "Off", was ? "Even" : "Off", from,
                mode && g_frameMode ? ": FrameMode 1 runs its own timing, Even waits for FrameMode 0" : "");
    }
}
static int __cdecl FpcRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    FpcIniOnce();
    v = StepValue((int)g_fpcMode, 2);
    if (v >= 0) FpcSet(v, "Options");
    return 0;
}
// v3.70 fix 2 (audit D7): the row can do something only in play above 30 fps with FrameMode 0 (Even holds nothing otherwise: pacediag
// FpcFrame's ok); look.inc LK65_PACING greys the row with a reason while this is 0
// v3.72 FPR: the row asked the rate in force ([0x5D5248]), but the Governor holds 30 while any menu shows (Options too), so the
// row was always grey where it is seen; it now asks the rate play will run at: the chosen rate under the monitor cap and the
// rate guard's step down, built as Governor builds `want` before its menu / cut-scene override
static int FpcPlayRate(void)
{
    int want = (int)g_fpsUser;
    if (g_fpsCap && want > g_fpsCap) want = g_fpsCap;
    if (g_frgCap && want > (int)g_frgCap) want = (int)g_frgCap;
    return want;
}
static int FpcRowLive(void) { return !g_frameMode && FpcPlayRate() > 30; }
static int __cdecl FpcRowGet(void) { FpcIniOnce(); return (int)g_fpcMode; }
static int __cdecl FpcRowDesc(void)
{
    Encode(g_txtFpc[FPCM_D], sizeof g_txtFpc[0], g_fpcMode ? OLW_DISPLAY_FRAME_PACING_VD_EVEN : OLW_DISPLAY_FRAME_PACING_VD_OFF);
    return FPC_ID0 + FPCM_D;
}
// the Options snapshot / changed / discard paths (as Movies): FpcSet writes the ini at once, so "No" puts both back
static void FpcSnapshot(void) { g_fpcSnap = (int)g_fpcMode; }                  // ResetPages
static int FpcChanged(void) { return g_snapOn && (int)g_fpcMode != g_fpcSnap; }  // PadChanged
static void FpcDiscard(void)                                                 // DiscardOwn ("No")
{
    if ((int)g_fpcMode != g_fpcSnap) FpcSet(g_fpcSnap, "Options: No at the exit");
}
