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
//
// v3.70 P5 (R2_PACING.md section 4): DirectInput's list is read on a worker thread (PwWorker), not on the game thread: in
// v3.69 each read took 214 - 450 ms while a Bluetooth LE pad dropped out, and two of them froze Room 302 for 383 ms. Why this
// is safe: the worker makes and uses its OWN IDirectInput8A (DirectInput8Create of the dinput8.dll the game loaded, GOG's, so
// the list is the one the game would see: the real list forwarded, else GOG's HID pads, else its fixed-GUID "Virtual
// Gamepad"); that object never leaves the worker thread, and the worker touches no game object. The game's IDirectInput8,
// its devices and effects stay on the game thread as before: the pad in use is judged (GetDeviceInfo, Poll / GetDeviceState /
// Acquire), a new pad is opened (CreateDevice by the listed instance GUID through the game's own object, so GOG's remaps and
// Refined's device hooks apply) and swapped in, all between two polls. Only plain data crosses: the copied DIDEVICEINSTANCEA
// list, handed over through one job slot (padwatch_sim.h PwJob: interlocked states, one owner at a time; test
// padwatch_job_test.c). DirectInput objects are not apartment-bound COM objects (DirectInput8Create, no CoCreateInstance),
// and two of them in one process is ordinary. The game thread never waits for the worker: it reads a finished result or
// nothing. The schedule is unchanged (the tries 0.3 / 1.2 / 3.5 s after a change, "judge the pad now" when the game comes
// back to the front): a due try asks the worker; its answer is applied at the next poll after it is ready. A result asked
// for before a newer change is dropped (that change's tries read again). Fallbacks to v3.69's read on the game thread (each
// logged with its time): the worker cannot start or make its object (or GOG hands back the game's own object), or the
// game's object does not know a listed GUID (CreateDevice DIERR_DEVICENOTREG: the game's own list is read once and the
// decision made again). The worker's object is never released (the process exit ends the thread; no DirectInput call
// under the loader lock).
#include "padwatch_sim.h"
#include "goginput_sim.h"  // v3.71 P3: GOG controller layer diagnostic (PwGogDiag)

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
static int g_pwThread = 1;           // v3.70 fix 2 (audit D6): [Input] PadWatchThread (hidden): 1 = the DirectInput list is read on its own thread, 0 = v3.69's read on the game thread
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

typedef struct { PwDevInst *a; int n; } PwListBuf;  // v3.70 P5: the list a read fills (the game's g_pwList or the worker's)
static BOOL CALLBACK PwEnumOne(const PwDevInst *d, void *ref)
{
    PwListBuf *const b = (PwListBuf *)ref;
    if (d && b && b->n < PW_MAX_CAND) {
        memcpy(&b->a[b->n], d, sizeof b->a[0]);
        b->a[b->n].tszProductName[259] = 0, b->a[b->n].tszInstanceName[259] = 0;
        ++b->n;
    }
    return TRUE;  // DIENUM_CONTINUE
}
// One read of DirectInput's game-controller list through di (EnumDevices(DI8DEVCLASS_GAMECTRL 4, DIEDFL_ATTACHEDONLY 1)):
// the count (0 on a failure), *ms its time, *hr its result. The thread that owns di calls it.
static int PwListRead(void *di, PwDevInst *a, double *ms, HRESULT *hr)
{
    PwListBuf b;
    LARGE_INTEGER q0, q1, qf;
    b.a = a, b.n = 0;
    QueryPerformanceCounter(&q0);
    *hr = ((HRESULT(__stdcall *)(void *, DWORD, PwEnumCb, void *, DWORD))PW_VT(di, 4))(di, 4, PwEnumOne, &b, 1);
    QueryPerformanceCounter(&q1);
    QueryPerformanceFrequency(&qf);
    *ms = qf.QuadPart ? (double)(q1.QuadPart - q0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0;
    return FAILED(*hr) ? 0 : b.n;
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
static void PwCheck(BYTE *in, DWORD now);
// The decision on DirectInput's list (g_pwList / g_pwN, read on the worker or, as in v3.69, on the game thread: onGame);
// game thread, after the game's poll. ms = the list read's time (the line says where it ran).
static void PwApply(BYTE *in, DWORD now, double ms, int onGame)
{
    void *const di = *(void **)in, *const cur = *(void **)(in + 0xC);
    PwDevInst ci;
    PwCand c[PW_MAX_CAND];
    PwCur pc;
    PwAct a;
    char curName[48] = "none", name[48];
    const char *const where = onGame ? "on the game thread" : "off the game thread";
    int i, haveCi;
    if (!di) return;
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
                Log("pad watch: \"%s\" is back %.1f s after the change: the game reads it again (the same device; list read in %.1f ms %s)",
                    curName, (now - g_pwSch.t0) / 1000.0, ms, where);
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
                    "go on; list read in %.1f ms %s)", curName, ms, where);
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
            if (!onGame && hr == (HRESULT)0x80040154L && !strcmp(step, "CreateDevice")) {  // v3.70 P5: DIERR_DEVICENOTREG: the game's
                if (LogQuota(&g_pwQ, 40))                                                   // object does not know the worker's GUID
                    Log("pad watch: \"%s\" is not known to the game's DirectInput (CreateDevice hr 80040154): its own list is read once "
                        "on the game thread", name);
                PwCheck(in, now);
                return;
            }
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
                "read in %.1f ms %s)", name, g_pwList[a.idx].guidProduct.Data1, eff ? ", vibration" : ", no vibration",
                a.act == PWA_REOPEN ? "opened again" : "opened", (now - g_pwSch.t0) / 1000.0, kPwWhy[a.why], curName, ms, where);
    }
}
// v3.69's read on the game thread (the fallbacks): EnumDevices through the game's object, then the decision; a slow read
// names its cost (R2 section 4: "pad watch: list read took 383 ms on the game thread")
static void PwCheck(BYTE *in, DWORD now)
{
    void *const di = *(void **)in;
    HRESULT hr;
    double ms;
    if (!di) return;
    g_pwN = PwListRead(di, g_pwList, &ms, &hr);
    if (ms >= 100.0) {
        if (LogQuota(&g_pwQ, 40)) Log("pad watch: DirectInput's list read took %.0f ms on the game thread (a frame held that long)", ms);
        if (LogQuota(&g_pwQA, 8)) LogAnomaly("pad watch", "the list read took %.0f ms on the game thread", ms);
    }
    PwApply(in, now, ms, 1);
}

// v3.70 P5: the worker thread and its own IDirectInput8A (see the header)
typedef HRESULT(WINAPI *PwDi8Create_t)(HINSTANCE, DWORD, const GUID *, void **, void *);
static PwJob g_pwJob;
static PwDevInst g_pwWList[PW_MAX_CAND];  // the worker's result (written while RUNNING, read while DONE)
static HANDLE g_pwEvt;                    // auto-reset: a request is waiting
static volatile LONG g_pwWState;          // 0 not started, 1 starting, 2 failed (v3.69's read on the game thread), 3 ready
static volatile LONG g_pwWHr;             // why it failed
static void *volatile g_pwGameDi;         // the game's object (only compared with the worker's, never used there)
static unsigned long g_pwGen;             // + 1 at every schedule start (a change, the first look, back in front)
static int g_pwWant, g_pwWorkerSaid, g_pwStuckSaid;
static void PwArm(DWORD t) { PwSchedArm(&g_pwSch, t); ++g_pwGen; }
static DWORD WINAPI PwWorker(void *unused)
{
    static const GUID kIidDi8A = { 0xBF798030, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };  // IID_IDirectInput8A
    const HMODULE m = GetModuleHandleA("dinput8.dll");
    const PwDi8Create_t make = m ? (PwDi8Create_t)GetProcAddress(m, "DirectInput8Create") : NULL;
    void *di = NULL;
    HRESULT hr = E_NOINTERFACE;
    (void)unused;
    __try {
        if (make) hr = make(GetModuleHandleA(NULL), 0x0800, &kIidDi8A, &di, NULL);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        hr = E_UNEXPECTED, di = NULL;
    }
    if (FAILED(hr) || !di || di == g_pwGameDi) {
        InterlockedExchange(&g_pwWHr, FAILED(hr) ? hr : !di ? E_POINTER : E_ACCESSDENIED);
        InterlockedExchange(&g_pwWState, 2);
        if (PwJobStart(&g_pwJob)) PwJobFinish(&g_pwJob, -1, 0.0, E_FAIL);  // a request already waiting: answered "no worker"
        return 0;
    }
    InterlockedExchange(&g_pwWState, 3);
    for (;;) {
        WaitForSingleObject(g_pwEvt, INFINITE);
        if (!PwJobStart(&g_pwJob)) continue;
        __try {
            double ms;
            HRESULT rh;
            const int n = PwListRead(di, g_pwWList, &ms, &rh);
            PwJobFinish(&g_pwJob, n, ms, rh);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            InterlockedExchange(&g_pwWHr, (LONG)GetExceptionCode());
            InterlockedExchange(&g_pwWState, 2);
            PwJobFinish(&g_pwJob, -1, 0.0, E_FAIL);
            return 0;  // its object is left as it is
        }
    }
}
// game thread: is the worker there (started at the first need)? 0 = use v3.69's read on the game thread
static int PwWorkerOk(BYTE *in)
{
    LONG st = g_pwWState;
    if (!g_pwThread) return 0;  // v3.70 fix 2 (audit D6): [Input] PadWatchThread=0: no second DirectInput object, v3.69's read
    if (st == 0) {
        HANDLE t;
        g_pwGameDi = *(void **)in;
        g_pwEvt = CreateEventA(NULL, FALSE, FALSE, NULL);
        InterlockedExchange(&g_pwWState, 1);
        t = g_pwEvt ? CreateThread(NULL, 64 * 1024, PwWorker, NULL, 0, NULL) : NULL;
        if (!t) {
            InterlockedExchange(&g_pwWHr, (LONG)GetLastError());
            InterlockedExchange(&g_pwWState, 2);
        } else
            CloseHandle(t);
        st = g_pwWState;
    }
    if (st == 2 && !g_pwWorkerSaid) {
        g_pwWorkerSaid = 1;
        Log("pad watch: the list-reading thread could not start or make its DirectInput object (%08lX): DirectInput's list is read "
            "on the game thread as in v3.69", (DWORD)g_pwWHr);
    }
    return st != 2;
}

// v3.71 P3 (the Xbox Series X report, QUEUE): once per session, on its own short-lived thread (never the frame path, never
// fatal: every read is optional, a failure only shortens the log line), log the dinput8.dll the game loaded (path, size, md5,
// file version) and whether goginput.ini has a section for each open game pad's VID / PID; when the dll is not GOG's current
// build or a pad has no section, say what to do. Read-only file access; the pure rules are goginput_sim.h.
static LONG g_pwGogStarted;
static DWORD WINAPI PwGogDiag(void *unused)
{
    char path[MAX_PATH] = "", md5[33] = "", ver[64] = "unknown", ini[MAX_PATH], *text = NULL;
    DWORD size = 0, got = 0;
    int dllRead = 0, dllCur = 0, iniRead = 0, padKnown = 0, padOk = 1, nPads = 0;
    (void)unused;
    __try {
        const HMODULE m = GetModuleHandleA("dinput8.dll");
        HANDLE h;
        if (!m || !GetModuleFileNameA(m, path, sizeof path) || strlen(path) >= sizeof path - 1) sprintf_s(path, sizeof path, "%sdinput8.dll", g_dir);
        h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            static BYTE buf[1 << 16];
            GgMd5 st;
            DWORD n, total = 0;
            GgMd5Init(&st);
            while (total < (16u << 20) && ReadFile(h, buf, sizeof buf, &n, NULL) && n) GgMd5Add(&st, buf, n), total += n;
            CloseHandle(h);
            size = total;
            GgMd5Hex(&st, md5);
            dllRead = 1;
            dllCur = GgDinputCurrent(size, md5);
        }
        if (dllRead) {  // the file version (version.dll, loaded here only: not on a frame, not under any lock of ours)
            const HMODULE v = LoadLibraryA("version.dll");
            typedef DWORD(WINAPI * Sz_t)(LPCSTR, LPDWORD);
            typedef BOOL(WINAPI * Gi_t)(LPCSTR, DWORD, DWORD, LPVOID);
            typedef BOOL(WINAPI * Q_t)(LPCVOID, LPCSTR, LPVOID *, PUINT);
            const Sz_t fs = v ? (Sz_t)GetProcAddress(v, "GetFileVersionInfoSizeA") : NULL;
            const Gi_t fg = v ? (Gi_t)GetProcAddress(v, "GetFileVersionInfoA") : NULL;
            const Q_t fq = v ? (Q_t)GetProcAddress(v, "VerQueryValueA") : NULL;
            if (fs && fg && fq) {
                DWORD z = 0;
                const DWORD n = fs(path, &z);
                if (n && n < (1u << 20)) {
                    void *blk = HeapAlloc(GetProcessHeap(), 0, n);
                    VS_FIXEDFILEINFO *ffi = NULL;
                    UINT fl = 0;
                    if (blk && fg(path, 0, n, blk) && fq(blk, "\\", (LPVOID *)&ffi, &fl) && ffi && fl >= sizeof *ffi)
                        sprintf_s(ver, sizeof ver, "%u.%u.%u.%u", HIWORD(ffi->dwFileVersionMS), LOWORD(ffi->dwFileVersionMS),
                                  HIWORD(ffi->dwFileVersionLS), LOWORD(ffi->dwFileVersionLS));
                    if (blk) HeapFree(GetProcessHeap(), 0, blk);
                }
            }
        }
        sprintf_s(ini, sizeof ini, "%sgoginput.ini", g_dir);
        h = CreateFileA(ini, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE) {
            const DWORD sz = GetFileSize(h, NULL);
            if (sz != INVALID_FILE_SIZE && sz <= (1u << 20)) {
                text = (char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sz + 1);
                if (text && ReadFile(h, text, sz, &got, NULL)) iniRead = 1, text[got] = 0;
            }
            CloseHandle(h);
        }
        Log("controller layer: dinput8.dll %s: %lu bytes, md5 %s, version %s%s", path, size, dllRead ? md5 : "unreadable", ver,
            !dllRead ? "" : dllCur ? " (GOG's current one)" : " (NOT GOG's current build: 608,256 bytes, md5 47f41841...)");
        {   // each game pad in Raw Input (usage page 1, usage 4 / 5): VID / PID and its goginput.ini section
            UINT n = 0, i;
            RAWINPUTDEVICELIST *list = NULL;
            if (GetRawInputDeviceList(NULL, &n, sizeof(RAWINPUTDEVICELIST)) == 0 && n && n <= 256)
                list = (RAWINPUTDEVICELIST *)HeapAlloc(GetProcessHeap(), 0, n * sizeof *list);
            if (list) {
                n = GetRawInputDeviceList(list, &n, sizeof(RAWINPUTDEVICELIST));
                for (i = 0; i < n && n != (UINT)-1 && nPads < 8; ++i) {
                    RID_DEVICE_INFO di;
                    UINT sz = sizeof di, nsz;
                    char name[256];
                    int has, xin;
                    if (list[i].dwType != RIM_TYPEHID) continue;
                    memset(&di, 0, sizeof di);
                    di.cbSize = sizeof di;
                    if (GetRawInputDeviceInfoA(list[i].hDevice, RIDI_DEVICEINFO, &di, &sz) == (UINT)-1) continue;
                    if (di.hid.usUsagePage != 1 || (di.hid.usUsage != 4 && di.hid.usUsage != 5)) continue;
                    name[0] = 0;
                    nsz = sizeof name;
                    if (GetRawInputDeviceInfoA(list[i].hDevice, RIDI_DEVICENAME, name, &nsz) == (UINT)-1) name[0] = 0;
                    name[sizeof name - 1] = 0;
                    xin = strstr(name, "IG_") != NULL || strstr(name, "ig_") != NULL;
                    has = iniRead && GgHasPadSection(text, di.hid.dwVendorId, di.hid.dwProductId);
                    ++nPads;
                    if (!xin) padKnown = 1, padOk = padOk && has;  // an XInput device is read through XInput, no section needed
                    Log("controller layer: pad VID %04lX PID %04lX%s: goginput.ini section %s", di.hid.dwVendorId, di.hid.dwProductId,
                        xin ? " (XInput device)" : "", !iniRead ? "unknown (goginput.ini not readable)" : has ? "found" : "NOT found");
                }
                HeapFree(GetProcessHeap(), 0, list);
            }
            if (!nPads) Log("controller layer: no game pad in the Raw Input list at the start (goginput.ini %s)", iniRead ? "read" : "not readable");
        }
        if (GgNeedsRepair(dllRead, dllCur, padKnown, iniRead, padOk)) Log("controller layer: %s", GG_REPAIR_LINE);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("controller layer: the diagnostic faulted (%08lX): skipped", GetExceptionCode());
    }
    if (text) HeapFree(GetProcessHeap(), 0, text);
    return 0;
}
static void PwGogDiagStart(void)  // the game thread, once: only creates the thread
{
    HANDLE t;
    if (InterlockedExchange(&g_pwGogStarted, 1)) return;
    t = CreateThread(NULL, 128 * 1024, PwGogDiag, NULL, 0, NULL);
    if (t) CloseHandle(t);
    else Log("controller layer: the diagnostic thread could not start (%lu): skipped", GetLastError());
}
// Every game poll (OmniSticks): the Raw Input pad list every 0.5 s (or at a WM_DEVICECHANGE hint), DirectInput's list at
// the scheduled tries after a change.
static void PwGameTick(void)
{
    BYTE *in;
    DWORD now;
    if (g_pwReady) PwGogDiagStart();  // v3.71 P3: once, a thread, whatever PadHotPlug says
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
            if (pads > 0 && (!cur || (have && PwIsVirtual(&d)))) PwArm(now - 300);  // a pad is there already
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
                PwArm(now);
            }
        }
        if (g_pwUnjudged && g_hwnd && GetForegroundWindow() == g_hwnd) {  // back in front: judge the listed pad now
            g_pwUnjudged = 0;
            PwArm(now - 300);
        }
        if (g_pwWState == 2 && PwJobReclaim(&g_pwJob)) g_pwWant = 1;  // v3.70 P5: the worker died with an ask waiting: run it here
        {  // v3.70 P5: a finished read (the worker's) first: it frees the slot for the next ask
            PwJob r;
            const int k = PwJobPeek(&g_pwJob, g_pwGen, &r);
            if (k != PWJT_NONE) {
                if (k == PWJT_OK && r.n >= 0) {
                    g_pwN = r.n < PW_MAX_CAND ? r.n : PW_MAX_CAND;
                    memcpy(g_pwList, g_pwWList, (size_t)g_pwN * sizeof g_pwList[0]);
                }
                PwJobRelease(&g_pwJob);
                g_pwStuckSaid = 0;
                if (r.n < 0) g_pwWant = 1;  // the worker is gone: the try runs on the game thread now
                else if (k == PWJT_OK) PwApply(in, now, r.ms, 0);
            }
        }
        if (PwSchedDue(&g_pwSch, now)) g_pwWant = 1;
        if (g_pwWant) {
            if (!PwWorkerOk(in)) {
                g_pwWant = 0;
                PwCheck(in, now);  // v3.69's read on the game thread
            } else if (PwJobAsk(&g_pwJob, g_pwGen, now)) {
                g_pwWant = 0;
                SetEvent(g_pwEvt);
            }  // else: a read is still out; asked when it is back
        }
        if (PwJobBusyMs(&g_pwJob, now) > 10000 && !g_pwStuckSaid) {  // the game never waits; the line says the worker is stuck
            g_pwStuckSaid = 1;
            Log("pad watch: DirectInput's list read has run %.1f s on its thread (a driver not answering): the game goes on; the "
                "pad watch waits for it", PwJobBusyMs(&g_pwJob, now) / 1000.0);
            if (LogQuota(&g_pwQA, 8)) LogAnomaly("pad watch", "the list read has run over 10 s on its thread");
        }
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
    // v3.70 fix 2 (audit D6): hidden [Input] PadWatchThread (default 1; 0 = v3.69's read on the game thread, no worker thread)
    IniStr("Input", "PadWatchThread", buf, sizeof buf);
    g_pwThread = buf[0] == '0' && !buf[1] ? 0 : 1;
    if (buf[0] && strcmp(buf, "0") && strcmp(buf, "1") && LogQuota(&g_pwQBad, 4))
        Log("pad watch: [Input] PadWatchThread=%s is not 0 or 1: 1 (on)", buf);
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
        Log("pad watch: %s ([Input] PadHotPlug %d, PadWatchThread %d): a pad plugged in or switched on while the game runs is opened within about a "
            "second, as the game's start opens one (the Raw Input pad list every 0.5 s and at WM_DEVICECHANGE, then DirectInput's "
            "list on its own thread (v3.70), the pad opened on the game thread after its poll, 005543C0); the pad in use keeps "
            "control; keyboard and mouse untouched",
            g_pwMode ? "in" : "off", (int)g_pwMode, g_pwThread);
    else
        Log("pad watch: OFF (%s): the game's pad from its start only", !g_omReady ? "the omni hook 005543C0 is not in" :
            "the game's joystick data format / force GUID / axis callback are not the stock exe's (another mod?)");
}
