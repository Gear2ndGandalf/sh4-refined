// ================================================================ v3.61 CT361: controller hot-plug ([Input] PadHotPlug)
// Plan: staging/v361_feedback/w6_controls/PLAN.md; pure rules padwatch_sim.h (test\padwatch_sim_test.c). Included by
// omni.inc (after omnilatch.inc); PwGameTick is called by OmniSticks (0x5543C0, InputPollPad 0x554390: right after the
// game's poll InputDIPoll 0x407C00 at 0x554391, on the game thread), PwDeviceChange by the window procedure (HookProc,
// WM_DEVICECHANGE), PwReadIni / PwIniReread by OmReadIni / OmIniReread. No code patch: the game's input object is changed
// between two of its polls, as its own Create 0x406980 fills it.
//
// The game (InputDI, [0x6E8EA4]; GOG v7, the stock exe md5 15a85581): +0x000 IDirectInput8A, +0x00C the joystick
// (IDirectInputDevice8A, DIJOYSTATE2), +0x290 its constant-force effect, +0x298 forceOn, +0x2A0 forceStopped. Create opens
// the first device of EnumDevices(DI8DEVCLASS_GAMECTRL 4, DIEDFL_ATTACHEDONLY 1) once (0x406AA3 .. 0x406B9D): CreateDevice,
// SetDataFormat(c_dfDIJoystick2 0x5D1E4C), SetCooperativeLevel(hwnd, 5) (Refined's hook makes it non-exclusive),
// EnumObjects(0x4065E0: every axis -1000 .. 1000), CreateEffect(GUID_ConstantForce 0x5D22D4, 0x38-byte DIEFFECT). The poll
// 0x4074C0 reads +0x00C only (a failed Poll: Acquire again; a failed GetDeviceState: no pad this frame); UpdateForce
// 0x406650 SetParameters(+DIEP_START) on +0x290 when forceOn changes against forceStopped.
// GOG's dinput8.dll (md5 47f41841): its EnumDevices (0x28001530) forwards the real DirectInput's list when that holds a
// game controller, else lists HID game pads it reads itself, else (goginput.ini hotplug = TRUE, flag 0x28092C98) one
// "Virtual Gamepad" (fixed GUID 0x2808F038). Refined opens a new pad exactly as Create does, with the same calls through the
// same IDirectInput8 (so GOG's remaps and Refined's own device hooks apply), and swaps +0x00C / +0x290 on the game thread
// between two polls. The old device and effect are stopped and unacquired, never released (GOG's wrapper threads may still
// use them; at most PW_MAX_SWAP a session). Keyboard and mouse (+0x004 / +0x008) are never touched.
#include "padwatch_sim.h"

#define PW_VT(o, i) ((*(void ***)(o))[i])
typedef struct {  // DIDEVICEINSTANCEA (0x244 bytes)
    DWORD dwSize;
    GUID guidInstance, guidProduct;
    DWORD dwDevType;
    char tszInstanceName[260], tszProductName[260];
    GUID guidFFDriver;
    WORD wUsagePage, wUsage;
} PwDevInst;
typedef char PwDevInstSize[sizeof(PwDevInst) == 0x244 ? 1 : -1];
typedef struct {  // DIEFFECT (0x38 bytes), as Create fills it at 0x406B37 .. 0x406B7F
    DWORD dwSize, dwFlags, dwDuration, dwSamplePeriod, dwGain, dwTriggerButton, dwTriggerRepeatInterval, cAxes;
    DWORD *rgdwAxes;
    LONG *rglDirection;
    void *lpEnvelope;
    DWORD cbTypeSpecificParams;
    void *lpvTypeSpecificParams;
    DWORD dwStartDelay;
} PwEffect;
typedef char PwEffectSize[sizeof(PwEffect) == 0x38 ? 1 : -1];
typedef BOOL(CALLBACK *PwEnumCb)(const PwDevInst *, void *);

static volatile LONG g_pwMode = 1;   // [Input] PadHotPlug
static int g_pwReady;                // the game's data checked, the tick hook (OmniSticks) in
static volatile LONG g_pwFault;      // faulted: off for this session
static volatile LONG g_pwHint;       // WM_DEVICECHANGE seen (the window thread): poll Raw Input at the next tick
static volatile LONG g_pwQ, g_pwQA, g_pwQBad;  // LogQuota: change lines, anomalies, unknown ini texts
static DWORD g_pwPollT, g_pwSig, g_pwPads; // the last Raw Input poll, its signature and pad count
static int g_pwSigSet, g_pwStartSaid, g_pwGoneSaid, g_pwSwaps, g_pwFullSaid;
static int g_pwUnjudged;               // a listed pad could not be judged (the game behind other windows): look again in front
static PwSched g_pwSch;
static PwDevInst g_pwList[PW_MAX_CAND];
static int g_pwN;
static void *g_pwPark[PW_MAX_SWAP * 2];  // the devices and effects swapped out (kept alive)
static int g_pwParkN;
static DWORD g_pwIgnored[PW_MAX_CAND];   // product ids already logged as "ignored while ... in use"
static int g_pwIgnoredN;
static HWND g_pwCoopHwnd;                // the window the game gave its devices (hkSetCoopLevel; else g_hwnd)
static DWORD g_pwOpened, g_pwGone, g_pwReopened;  // this session's counts

static void PwNote(const char *why) { InterlockedExchange(&g_pwHint, 1); (void)why; }
// WM_DEVICECHANGE (the game window's procedure): DBT_DEVNODES_CHANGED 7, DBT_DEVICEARRIVAL 0x8000,
// DBT_DEVICEREMOVECOMPLETE 0x8004: the next tick reads the Raw Input list (cheap) instead of waiting for its 0.5 s poll.
static void PwDeviceChange(WPARAM wp)
{
    if (wp == 7 || wp == 0x8000 || wp == 0x8004) PwNote("WM_DEVICECHANGE");
}

// The pads in the Raw Input list (game thread, every 0.5 s): their count and signature (padwatch_sim.h PwSigMix).
static int PwRawPads(DWORD *sig)
{
    RAWINPUTDEVICELIST list[64];
    UINT n = 64, i;
    int pads = 0;
    DWORD s = PwSigStart();
    *sig = s;
    if (GetRawInputDeviceList(list, &n, sizeof list[0]) == (UINT)-1) return -1;  // more than 64 devices: n = the count
    for (i = 0; i < n; ++i) {
        RID_DEVICE_INFO info;
        UINT size = sizeof info;
        if (list[i].dwType != RIM_TYPEHID) continue;
        info.cbSize = sizeof info;
        if (GetRawInputDeviceInfoA(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == (UINT)-1) continue;
        if (!PwIsPadUsage(info.hid.usUsagePage, info.hid.usUsage)) continue;
        s = PwSigMix(s, (DWORD)(ULONG_PTR)list[i].hDevice);
        ++pads;
    }
    *sig = PwSigMix(s, (DWORD)pads);
    return pads;
}

static BOOL CALLBACK PwEnumOne(const PwDevInst *d, void *ref)
{
    (void)ref;
    if (d && g_pwN < PW_MAX_CAND) {
        memcpy(&g_pwList[g_pwN], d, sizeof g_pwList[0]);
        g_pwList[g_pwN].tszProductName[259] = 0;
        ++g_pwN;
    }
    return TRUE;  // DIENUM_CONTINUE
}
static int PwIsVirtual(const PwDevInst *d) { return !strcmp(d->tszProductName, "Virtual Gamepad") || !strcmp(d->tszInstanceName, "Virtual Gamepad"); }
static void PwName(const PwDevInst *d, char *out, size_t n)  // printable, at most 47 characters
{
    size_t i, k = 0;
    const char *s = d->tszProductName[0] ? d->tszProductName : d->tszInstanceName;
    for (i = 0; s[i] && k + 1 < n && k < 47; ++i) out[k++] = s[i] >= 0x20 && s[i] < 0x7F ? s[i] : '?';
    out[k] = 0;
    if (!k) strcpy_s(out, n, "a pad without a name");
}
// The game's pad: its instance (GetDeviceInfo, vtable 15); 0 = none or no answer.
static int PwCurInfo(void *dev, PwDevInst *d)
{
    memset(d, 0, sizeof *d);
    d->dwSize = sizeof *d;
    if (!dev) return 0;
    return SUCCEEDED(((HRESULT(__stdcall *)(void *, PwDevInst *))PW_VT(dev, 15))(dev, d));
}
// Does the game's pad read? Only judged with the game window in front (a background read may fail as a focus loss):
// Poll (25), GetDeviceState (9), once more after an Acquire (7). 1 / 0, -1 = not judged.
static int PwReads(void *dev)
{
    BYTE js[0x110];
    HRESULT hr;
    if (!dev || !g_hwnd || GetForegroundWindow() != g_hwnd) return -1;
    ((HRESULT(__stdcall *)(void *))PW_VT(dev, 25))(dev);
    hr = ((HRESULT(__stdcall *)(void *, DWORD, void *))PW_VT(dev, 9))(dev, sizeof js, js);
    if (SUCCEEDED(hr)) return 1;
    ((HRESULT(__stdcall *)(void *))PW_VT(dev, 7))(dev);
    hr = ((HRESULT(__stdcall *)(void *, DWORD, void *))PW_VT(dev, 9))(dev, sizeof js, js);
    return SUCCEEDED(hr) ? 1 : 0;
}
// Open a pad as Create does (0x406AC0 .. 0x406B9D). 1 = *dev (and maybe *eff) ready; 0 = nothing kept (*step, *hr say why).
static int PwOpen(void *di, const GUID *g, void **dev, void **eff, const char **step, HRESULT *hr)
{
    DWORD axes[2] = { 0, 4 };  // DIJOYSTATE2 lX, lY
    LONG dir[2] = { 0, 0 };
    LONG force = 0;            // DICONSTANTFORCE
    PwEffect e;
    HWND hwnd = g_pwCoopHwnd ? g_pwCoopHwnd : g_hwnd;
    void *d = NULL;
    *dev = *eff = NULL;
    *step = "CreateDevice";
    *hr = ((HRESULT(__stdcall *)(void *, const GUID *, void **, void *))PW_VT(di, 3))(di, g, &d, NULL);
    if (FAILED(*hr) || !d) return 0;
    *step = "SetDataFormat";
    *hr = ((HRESULT(__stdcall *)(void *, const void *))PW_VT(d, 11))(d, (const void *)(ULONG_PTR)0x5D1E4C);  // c_dfDIJoystick2
    if (SUCCEEDED(*hr)) {
        *step = "SetCooperativeLevel";
        *hr = hwnd ? ((HRESULT(__stdcall *)(void *, HWND, DWORD))PW_VT(d, 13))(d, hwnd, 5) : E_HANDLE;
    }
    if (SUCCEEDED(*hr)) {
        *step = "EnumObjects";
        *hr = ((HRESULT(__stdcall *)(void *, void *, void *, DWORD))PW_VT(d, 4))(d, (void *)(ULONG_PTR)0x4065E0, d, 0);
    }
    if (FAILED(*hr)) {
        ((ULONG(__stdcall *)(void *))PW_VT(d, 2))(d);  // our own new device, never seen by the game
        return 0;
    }
    memset(&e, 0, sizeof e);
    e.dwSize = sizeof e, e.dwFlags = 0x12, e.dwDuration = 0xFFFFFFFF, e.dwGain = 10000, e.dwTriggerButton = 0xFFFFFFFF;
    e.cAxes = 1, e.rgdwAxes = axes, e.rglDirection = dir, e.cbTypeSpecificParams = sizeof force, e.lpvTypeSpecificParams = &force;
    if (FAILED(((HRESULT(__stdcall *)(void *, const void *, PwEffect *, void **, void *))PW_VT(d, 18))(
            d, (const void *)(ULONG_PTR)0x5D22D4, &e, eff, NULL)))  // GUID_ConstantForce (the game too goes on without one)
        *eff = NULL;
    ((HRESULT(__stdcall *)(void *))PW_VT(d, 7))(d);  // Acquire (the poll acquires again if this fails)
    *dev = d;
    return 1;
}
// Put the new pad into the game's object between two polls; the old one is stopped, unacquired and kept.
static void PwSwap(BYTE *in, void *dev, void *eff)
{
    void *const oldDev = *(void **)(in + 0xC), *const oldEff = *(void **)(in + 0x290);
    if (oldEff) ((HRESULT(__stdcall *)(void *))PW_VT(oldEff, 8))(oldEff);  // IDirectInputEffect::Stop
    if (oldDev) ((HRESULT(__stdcall *)(void *))PW_VT(oldDev, 8))(oldDev);  // Unacquire
    *(void **)(in + 0x290) = eff;
    *(int *)(in + 0x2A0) = 1;  // forceStopped: UpdateForce starts the new effect when the game vibrates (forceOn)
    *(void **)(in + 0xC) = dev;
    if (oldDev && g_pwParkN < (int)(sizeof g_pwPark / sizeof g_pwPark[0])) g_pwPark[g_pwParkN++] = oldDev;
    if (oldEff && g_pwParkN < (int)(sizeof g_pwPark / sizeof g_pwPark[0])) g_pwPark[g_pwParkN++] = oldEff;
    ++g_pwSwaps;
}

static const char *const kPwWhy[] = { "kept", "the game had no pad", "the game read GOG's stand-in \"Virtual Gamepad\"",
                                      "the pad in use is gone", "it stopped reading", "gone", "none" };
// One read of DirectInput's list and its decision (game thread, after the game's poll).
static void PwCheck(BYTE *in, DWORD now)
{
    void *const di = *(void **)in, *const cur = *(void **)(in + 0xC);
    PwDevInst ci;
    PwCand c[PW_MAX_CAND];
    PwCur pc;
    PwAct a;
    LARGE_INTEGER q0, q1, qf;
    char curName[48] = "none", name[48];
    int i, haveCi;
    double ms;
    if (!di) return;
    QueryPerformanceCounter(&q0);
    g_pwN = 0;
    if (FAILED(((HRESULT(__stdcall *)(void *, DWORD, PwEnumCb, void *, DWORD))PW_VT(di, 4))(di, 4, PwEnumOne, NULL, 1))) g_pwN = 0;
    haveCi = PwCurInfo(cur, &ci);
    if (haveCi) PwName(&ci, curName, sizeof curName);
    pc.kind = !cur ? PWK_NONE : haveCi && PwIsVirtual(&ci) ? PWK_VIRTUAL : PWK_REAL;
    for (i = 0; i < g_pwN; ++i) {
        c[i].kind = PwIsVirtual(&g_pwList[i]) ? PWK_VIRTUAL : PWK_REAL;
        c[i].same = haveCi && !memcmp(&g_pwList[i].guidInstance, &ci.guidInstance, sizeof(GUID));
    }
    pc.reads = 1;
    if (pc.kind == PWK_REAL) {
        for (i = 0; i < g_pwN && !c[i].same; ++i) {}
        if (i < g_pwN) pc.reads = PwReads(cur);
    }
    a = PwDecide(c, g_pwN, pc);
    QueryPerformanceCounter(&q1);
    QueryPerformanceFrequency(&qf);
    ms = qf.QuadPart ? (double)(q1.QuadPart - q0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0;
    for (i = 0; i < g_pwN; ++i) {  // a second pad: ignored while one is in use (once per product)
        int k;
        if (c[i].same || c[i].kind != PWK_REAL || (a.act == PWA_SWITCH && a.idx == i)) continue;
        for (k = 0; k < g_pwIgnoredN && g_pwIgnored[k] != g_pwList[i].guidProduct.Data1; ++k) {}
        if (k < g_pwIgnoredN || pc.kind != PWK_REAL || (a.act != PWA_KEEP && a.act != PWA_REOPEN)) continue;
        if (g_pwIgnoredN < PW_MAX_CAND) g_pwIgnored[g_pwIgnoredN++] = g_pwList[i].guidProduct.Data1;
        PwName(&g_pwList[i], name, sizeof name);
        if (LogQuota(&g_pwQ, 40))
            Log("pad watch: \"%s\" (product %08lX) is connected too: ignored while \"%s\" is in use (one pad at a time)", name,
                g_pwList[i].guidProduct.Data1, curName);
    }
    if (a.act == PWA_KEEP) {
        if (g_pwGoneSaid && pc.kind == PWK_REAL && pc.reads != 0) {
            g_pwGoneSaid = 0;
            if (LogQuota(&g_pwQ, 40))
                Log("pad watch: \"%s\" is back %.1f s after the change: the game reads it again (the same device; list read in %.1f ms)",
                    curName, (now - g_pwSch.t0) / 1000.0, ms);
        }
        if (pc.kind == PWK_REAL && pc.reads != -1) PwSchedEnd(&g_pwSch);
        g_pwUnjudged = pc.kind == PWK_REAL && pc.reads == -1;
        return;
    }
    if (a.act == PWA_WAIT) {
        if (a.why == PWW_GONE_WAIT && !g_pwGoneSaid) {
            g_pwGoneSaid = 1;
            ++g_pwGone;
            if (LogQuota(&g_pwQ, 40))
                Log("pad watch: \"%s\" is gone (unplugged or switched off): no other pad, the game waits for it (keyboard and mouse "
                    "go on; list read in %.1f ms)", curName, ms);
        }
        return;
    }
    if (g_pwSwaps >= PW_MAX_SWAP) {
        if (!g_pwFullSaid) {
            g_pwFullSaid = 1;
            Log("pad watch: %d pad switches this session: no more until the next start (each keeps its old device)", g_pwSwaps);
            if (LogQuota(&g_pwQA, 8)) LogAnomaly("pad watch", "%d pad switches in one session: no more until the next start", g_pwSwaps);
        }
        PwSchedEnd(&g_pwSch);
        return;
    }
    {
        void *dev, *eff;
        const char *step;
        HRESULT hr;
        PwName(&g_pwList[a.idx], name, sizeof name);
        if (!PwOpen(di, &g_pwList[a.idx].guidInstance, &dev, &eff, &step, &hr)) {
            if (LogQuota(&g_pwQ, 40))
                Log("pad watch: \"%s\" could not be opened (%s hr %08lX): the game keeps \"%s\"", name, step, (DWORD)hr, curName);
            if (LogQuota(&g_pwQA, 8)) LogAnomaly("pad watch", "\"%s\" could not be opened (%s hr %08lX)", name, step, (DWORD)hr);
            return;  // the next try (if any) reads the list again
        }
        PwSwap(in, dev, eff);
        PwSchedEnd(&g_pwSch);
        g_pwGoneSaid = 0;
        if (a.act == PWA_REOPEN) ++g_pwReopened; else ++g_pwOpened;
        if (a.why == PWW_GONE_OTHER) ++g_pwGone;
        if (LogQuota(&g_pwQ, 40))
            Log("pad watch: \"%s\" (product %08lX%s) %s %.1f s after the change: the game reads it now (%s; it read \"%s\"; list "
                "read and pad opened in %.1f ms)", name, g_pwList[a.idx].guidProduct.Data1, eff ? ", vibration" : ", no vibration",
                a.act == PWA_REOPEN ? "opened again" : "opened", (now - g_pwSch.t0) / 1000.0, kPwWhy[a.why], curName, ms);
    }
}

// Every game poll (OmniSticks): the Raw Input pad list every 0.5 s (or at a WM_DEVICECHANGE hint), DirectInput's list at
// the scheduled tries after a change.
static void PwGameTick(void)
{
    BYTE *in;
    DWORD now;
    if (!g_pwReady || !g_pwMode || g_pwFault) return;
    in = *(BYTE *volatile *)0x6E8EA4;
    if (!in || !*(void **)in || !*(void **)(in + 4)) return;  // the input object is not made yet (no keyboard yet)
    now = GetTickCount();
    __try {
        const int hint = InterlockedExchange(&g_pwHint, 0) != 0;
        if (!g_pwStartSaid) {
            PwDevInst d;
            char nm[48] = "none";
            void *const cur = *(void **)(in + 0xC);
            DWORD sig;
            const int pads = PwRawPads(&sig);
            const int have = PwCurInfo(cur, &d);
            g_pwStartSaid = 1;
            if (have) PwName(&d, nm, sizeof nm);
            g_pwSig = sig, g_pwPads = (DWORD)pads, g_pwSigSet = 1, g_pwPollT = now;
            Log("pad watch: the game's pad at its start: %s%s%s%s (%d pad(s) in the Raw Input list)", cur ? "\"" : "", nm,
                cur ? "\"" : "", !cur ? "" : have && PwIsVirtual(&d) ? " (GOG's stand-in while no pad was found)" : "", pads);
            if (pads > 0 && (!cur || (have && PwIsVirtual(&d)))) PwSchedArm(&g_pwSch, now - 300);  // a pad is there already
        }
        if (PwPollDue(g_pwPollT, now, hint)) {
            DWORD sig;
            const int pads = PwRawPads(&sig);
            g_pwPollT = now;
            if (pads >= 0 && (!g_pwSigSet || sig != g_pwSig)) {
                if (g_pwSigSet && LogQuota(&g_pwQ, 40))
                    LogV("pad watch: the Raw Input pad list changed (%lu -> %d pad(s)%s): DirectInput's list is read in 0.3, 1.2 and "
                         "3.5 s", g_pwPads, pads, hint ? ", after WM_DEVICECHANGE" : "");
                g_pwSig = sig, g_pwPads = (DWORD)pads, g_pwSigSet = 1;
                PwSchedArm(&g_pwSch, now);
            }
        }
        if (g_pwUnjudged && g_hwnd && GetForegroundWindow() == g_hwnd) {  // back in front: judge the listed pad now
            g_pwUnjudged = 0;
            PwSchedArm(&g_pwSch, now - 300);
        }
        if (PwSchedDue(&g_pwSch, now)) PwCheck(in, now);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_pwFault, 1);
        Log("pad watch: faulted (code %08lX): off for this session (the game keeps the pad it has)", GetExceptionCode());
        LogAnomaly("pad watch", "the hot-plug check faulted: off for this session");
    }
}

static void PwReadIni(void)  // OmReadIni (the start)
{
    char buf[32];
    int known;
    IniStr("Input", "PadHotPlug", buf, sizeof buf);
    g_pwMode = PwParse(buf, &known);
    if (!known && LogQuota(&g_pwQBad, 4)) Log("pad watch: [Input] PadHotPlug=%s is not 0 or 1: 1 (on)", buf);
}
static void PwIniReread(void)  // OmIniReread (SH4Refined.ini changed while the game runs)
{
    char buf[32];
    int known, v;
    if (g_iniFallback) return;
    GetPrivateProfileStringA("Input", "PadHotPlug", "1", buf, sizeof buf, g_iniPath);
    v = PwParse(buf, &known);
    if (!known && LogQuota(&g_pwQBad, 4)) Log("pad watch: [Input] PadHotPlug=%s is not 0 or 1: 1 (on)", buf);
    if (v != g_pwMode) {
        Log("pad watch: [Input] PadHotPlug read again: %d (was %d)", v, (int)g_pwMode);
        InterlockedExchange(&g_pwMode, v);
        if (v) g_pwSigSet = 0;  // a fresh look at the next poll
    }
}
// OmInstall, after the omni set: the game's data that Create uses must be the stock exe's.
static void PwInstall(void)
{
    static const BYTE kFmt[20] = { 0x18, 0, 0, 0, 0x10, 0, 0, 0, 0x01, 0, 0, 0, 0x10, 0x01, 0, 0, 0xA4, 0, 0, 0 };  // c_dfDIJoystick2
    static const BYTE kCf[16] = { 0x20, 0x1C, 0x54, 0x13, 0x33, 0x8E, 0xD0, 0x11, 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 };
    static const BYTE kAxisCb[12] = { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x40, 0x18, 0x83, 0xEC, 0x18, 0xA8, 0x03 };  // 0x4065E0
    const int data = !memcmp((const void *)(ULONG_PTR)0x5D1E4C, kFmt, sizeof kFmt) &&
                     !memcmp((const void *)(ULONG_PTR)0x5D22D4, kCf, sizeof kCf) &&
                     !memcmp((const void *)(ULONG_PTR)0x4065E0, kAxisCb, sizeof kAxisCb);
    PwSchedInit(&g_pwSch);
    g_pwReady = g_omReady && data;
    if (g_pwReady)
        Log("pad watch: %s ([Input] PadHotPlug %d): a pad plugged in or switched on while the game runs is opened within about a "
            "second, as the game's start opens one (the Raw Input pad list every 0.5 s and at WM_DEVICECHANGE, then DirectInput's "
            "list on the game thread after its poll, 005543C0); the pad in use keeps control; keyboard and mouse untouched",
            g_pwMode ? "in" : "off", (int)g_pwMode);
    else
        Log("pad watch: OFF (%s): the game's pad from its start only", !g_omReady ? "the omni hook 005543C0 is not in" :
            "the game's joystick data format / force GUID / axis callback are not the stock exe's (another mod?)");
}
