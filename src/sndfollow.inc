// ================================================================ v3.60 SD360: the game's sound follows the device; Sound > Audio Device
// Plan: staging/v360_feedback/w9_sound/PLAN.md (LOGCHECK_v359.md section 3; USER_FEEDBACK_v359 QA 1 and improvement 1). Included
// by sound.inc after the device watch's helpers (SdName, g_sdCs) and before its thread. Pure rules: sndfollow_sim.h.
// - The start: the 5-byte call at 0x40C10C (`E8 9F 2E 1A 00`, SndMgr::func_0040C0F0's DirectSoundCreate8(NULL) through the
//   import thunk 0x5AEFB0) calls SdvCreate8, which passes the Audio Device's GUID ([Sound] Device) and falls back to the
//   game's own NULL (Windows' default) with a log line when that device cannot be opened. Byte-checked with its neighbours,
//   rolled back, listed in SH4WM_Patches (Poke), behind the hidden [Sound] AudioDevice=1. Not a Playable Eileen or cheat-
//   table site (ct_conflicts.py --span 40C10C-40C110: none).
// - The list: the watch thread lists the active output devices (MMDevAPI: id, friendly name, PKEY_AudioEndpoint_GUID =
//   DirectSound's GUID) at its start and at every device event; the game thread copies it for the row.
// - The follow (hidden [Sound] FollowDevice=1): when the device DirectSound plays on is gone (its state, a create that
//   failed, the keep-awake buffer lost), or the target (the Audio Device when it is connected, else Windows' default) is
//   another device, the frame end (the game thread, between two game ticks) makes DirectSound again on the target after
//   [Sound] FollowSettle ms (500; v3.61 SD361: was 2000) of quiet, never while Quick Load holds the sound, a stream's header is still being read
//   (3 s at most) or within 1 s of the last re-make (v3.61 SD361: was 4 s; a pick is not held). All or nothing for the device: the new DirectSound, its cooperative
//   level (the game's window 0x6E7D90, priority), the primary and its 3D listener (rolloff 0.7, doppler 0.5, as 0x40C0F0)
//   and a probe buffer must all work, else everything new is released and the game stays where it was (silent), retried
//   after 1, 2, 4, 8, 16 s (v3.61 SD361: was 3, 6, 12, 24), then given up until the next device event. Then every buffer the game holds is made again on the
//   new device: the 60 SndPack slots (2D, 3D with its parameters, the music layers, the Waves Reverb with the area's preset)
//   and the 4 stream channels: the old contents copied when the old device still answers (a default change), else a
//   slot is filled again from its read position (the game's own fill: sndfollow_sim.h SdfRefill) and a stream channel gets
//   its decoded quarters back; volume, pan, the play cursor and the play state (paused requests stay stopped) kept; a buffer
//   that cannot be made becomes a silent stand-in (snddummy_sim.h), so the game's quarter logic runs on. Idle slots get a
//   stand-in. The three device pointers (gSndMgr+4 0x6E8FDC, SndVoice+4 0x6E8FE8, SndPack+0x2004 0xEC7564) and the
//   listener (0x6E8FE0) are swapped, the old buffers, listener and device released (in that order), Refined's keep-awake
//   buffer made again, the device watch and the session mute pointed at the new device (behind other windows its session
//   is muted at once). The v3.59 lost-device guard stays underneath.
// - v3.61 SD361 (USER_FEEDBACK_v360 QA 2): snappier: 0.5 s of quiet after a notification (FollowSettle, was 2 s), a pick in the
//   row at once (0.25 s, the 1 s gap between two re-makes waived), the first retry after 1 s; the done line says how long it took
//   from Windows' notification (the callback's tick, g_sdfNoteAt) or the pick to the sound back.
// - Films (the DirectShow graph of 0x413450, a DirectSound Renderer per film) open Windows' default when each film starts:
//   with Default they follow; a chosen Audio Device is not given to them (a hook of its own, not built).
#include "sndfollow_sim.h"

#define SDF_MGR ((BYTE *)0x6E8FD8)                                // gSndMgr
#define SDF_HWND (*(HWND volatile *)0x6E7D90)                      // the window the game's DirectSound cooperates with
#define SDF_LISTENER (*(void *volatile *)0x6E8FE0)                 // gSndMgr.listener (IDirectSound3DListener *)
#define SDF_VDEV (*(void *volatile *)0x6E8FE8)                     // SndVoice.ds
#define SDF_PDEV (*(void *volatile *)(SND_PACK + 0x2004))          // SndPack.ds
#define SDF_SLOT(i) (SND_PACK + 0x10F8 + 0x40 * (i))               // SndPackSlot: active +0, buf +4, pos +8, qstate +0x20, quarter +0x24,
                                                                   // rd +0x28, loopStart +0x2C, end +0x30, loop +0x34, buf3d +0x38, reverb +0x3C
#define SDF_CH(r) ((BYTE *)0x6E8FE4 + 0x12C00C + 0x1AC0C8 * (r))   // SndVoiceCh: active +0, state +1, dirty +2, channels +0x5C, rate +0x60,
                                                                   // qstate +0x94, pq +0xA1, pcm +0xC4, buf +0x1AC0C4
typedef HRESULT(WINAPI *SdvCreate8_t)(const GUID *, void **, void *);
#define SDV_DSC8 ((SdvCreate8_t)0x5AEFB0)                          // the exe's import thunk of DirectSoundCreate8 (jmp [5B7020h])
typedef HRESULT(__stdcall *SdfCoop_t)(void *, HWND, DWORD);
typedef HRESULT(__stdcall *SdfPos_t)(void *, DWORD *, DWORD *);
typedef HRESULT(__stdcall *SdfFmt_t)(void *, void *, DWORD, DWORD *);
typedef HRESULT(__stdcall *SdfGetL_t)(void *, LONG *);
typedef HRESULT(__stdcall *SdfSetL_t)(void *, LONG);
typedef HRESULT(__stdcall *SdfSetPos_t)(void *, DWORD);
typedef HRESULT(__stdcall *SdfNone_t)(void *);
typedef HRESULT(__stdcall *Sdf3All_t)(void *, Sdb3D *);
typedef HRESULT(__stdcall *Sdf3SetAll_t)(void *, const Sdb3D *, DWORD);
typedef HRESULT(__stdcall *SdfSetF_t)(void *, float, DWORD);
typedef HRESULT(__stdcall *Sdf3Set3_t)(void *, float, float, float, DWORD);
typedef HRESULT(__stdcall *SdfRevSet_t)(void *, const void *);

// ---------------------------------------------------------------- state
static int g_sdvOn = 1;              // hidden [Sound] AudioDevice: the row and the 0x40C10C site
static int g_sdfOn = 1;              // hidden [Sound] FollowDevice: the live re-make
static int g_sdfOpenThread = 1;      // v3.61 SD361: hidden [Sound] FollowOpenThread: the device open off the game thread (SdfPrep)
static DWORD g_sdfSettle = SDF_SETTLE_DEF;  // hidden [Sound] FollowSettle (ms)
static int g_sdvSiteOn;              // 0x40C10C is ours
static int g_sdvHave;                // [Sound] Device names a device (else Default)
static GUID g_sdvGuid;
static char g_sdvName[SDV_NAME];     // [Sound] DeviceName
static int g_sdvStartChosen = -1;    // the start: 1 = DirectSound made on the Audio Device, 0 = the game's own NULL, -1 = not by the site
// the list (the watch thread writes it under g_sdCs; g_sdvSeq tells the game thread)
static SdvDev g_sdvList[SDV_DEVS];
static int g_sdvN;
static WCHAR g_sdvDefId[SDV_ID];     // Windows' default render device (console role: DirectSound's default)
static volatile LONG g_sdvSeq;
// the game thread's copy and the row
static SdvDev g_sdvMine[SDV_DEVS];
static int g_sdvMineN;
static WCHAR g_sdvMineDef[SDV_ID];
static LONG g_sdvMineSeq = -1;
static SdvItem g_sdvItems[SDV_MAX];
static int g_sdvItemN = 1, g_sdvCur;
static int g_snapSdvHave = -1;       // the row's snapshot (Options opened)
static GUID g_snapSdvGuid;
static char g_snapSdvName[SDV_NAME];
// the follow (the game thread)
static SdfState g_sdf;
static WCHAR g_sdfCurId[SDV_ID];     // the endpoint DirectSound plays on now
static LONG g_sdfGoneMark;           // the stand-ins handed out when DirectSound was last made
static DWORD g_sdfStreamFrom;        // since when a stream has been starting
static int g_sdfDone, g_sdfFails, g_sdfSaidGiveUp;
static long g_sdfLatMax = -1;        // v3.61 SD361: the longest time from a notification (or pick) to the sound back this session
// texts (MSG_V60 + 128 .. 143: SD360's ids; 12 used)
enum { SDVM_L, SDVM_D, SDVM_V0, SDVM_N = SDVM_V0 + SDV_MAX };
#define SDVM_BASE (MSG_V60 + 128)
typedef char SdvTextsFit[SDVM_N <= 16 ? 1 : -1];
static BYTE g_txtSdv[SDVM_N][192];
static DWORD g_sdvIds[SDV_MAX];
static const BYTE *SdvText(int id)
{
    const int i = id - SDVM_BASE;
    return g_txtSdv[i >= 0 && i < SDVM_N ? i : SDVM_D];
}

// ---------------------------------------------------------------- the ini (SndReadIni) and the start site (SndInstall)
static void SdvReadIni(void)
{
    char t[160];
    int v;
    g_sdvOn = GetPrivateProfileIntA("Sound", "AudioDevice", 1, g_iniPath) != 0;   // hidden
    g_sdfOn = GetPrivateProfileIntA("Sound", "FollowDevice", 1, g_iniPath) != 0;  // hidden
    g_sdfOpenThread = GetPrivateProfileIntA("Sound", "FollowOpenThread", 1, g_iniPath) != 0;  // v3.61 SD361: hidden (0 = the open on the game thread)
    v = GetPrivateProfileIntA("Sound", "FollowSettle", (int)SDF_SETTLE_DEF, g_iniPath);  // hidden, ms
    if (v < (int)SDF_SETTLE_MIN || v > (int)SDF_SETTLE_MAX) {
        Log("sound: [Sound] FollowSettle=%d is not %u to %u (ms): %u", v, SDF_SETTLE_MIN, SDF_SETTLE_MAX, SDF_SETTLE_DEF);
        v = (int)SDF_SETTLE_DEF;
    }
    g_sdfSettle = (DWORD)v;
    IniStr("Sound", "Device", t, sizeof t);
    v = SdfParseDevice(t, &g_sdvGuid);
    if (v < 0) Log("sound: [Sound] Device=\"%s\" is neither Default nor a device's {GUID}: Default", t);
    g_sdvHave = v > 0;
    IniStr("Sound", "DeviceName", g_sdvName, sizeof g_sdvName);
    if (!g_sdvOn) g_sdvHave = 0;
}
static void SdvIniWrite(void)
{
    char g[48];
    if (g_sdvHave) SdfFmtGuid(&g_sdvGuid, g, sizeof g);
    else strcpy_s(g, sizeof g, "Default");
    SndIniWrite("Device", g, "Audio Device");
    SndIniWrite("DeviceName", g_sdvHave ? g_sdvName : "", "Audio Device");
}
// 0x40C10C (call 0x5AEFB0): SndMgr::func_0040C0F0's DirectSoundCreate8(NULL, &gSndMgr.ds, NULL); the game thread, once
static HRESULT __stdcall SdvCreate8(const GUID *g, void **pp, void *outer)
{
    HRESULT hr = E_UNEXPECTED;
    char gs[48];
    if (g_sdvHave && pp) {
        SdfFmtGuid(&g_sdvGuid, gs, sizeof gs);
        __try {
            hr = SDV_DSC8(&g_sdvGuid, pp, outer);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            hr = E_UNEXPECTED;
        }
        if (SUCCEEDED(hr) && *pp) {
            g_sdvStartChosen = 1;
            Log("sound: audio device: DirectSound made on your Audio Device \"%s\" (%s)", g_sdvName[0] ? g_sdvName : "?", gs);
            return hr;
        }
        *pp = NULL;
        Log("sound: audio device: your Audio Device \"%s\" (%s) could not be opened (hr %08lX; not connected?): Windows' default "
            "instead; the choice is kept%s", g_sdvName[0] ? g_sdvName : "?", gs, (unsigned long)hr,
            g_sdfOn ? ": the sound moves to it when it is connected" : " for the next start");
    }
    g_sdvStartChosen = 0;
    return SDV_DSC8(g, pp, outer);
}
static void SdvSiteInstall(void)
{
    static const BYTE kCall[5] = { 0xE8, 0x9F, 0x2E, 0x1A, 0x00 };  // call 0x5AEFB0
    static const Site kAround = { 0x40C100, { 0x6A, 0x00, 0x8D, 0x73, 0x04, 0x56, 0x6A, 0x00, 0x89, 0x44, 0x24, 0x3C, 0xE8, 0x9F, 0x2E,
                                              0x1A, 0x00, 0x85, 0xC0, 0x0F, 0x8C }, 21 };  // push 0; lea esi,[ebx+4]; push esi; push 0; ...; call; test eax,eax; jl
    static const Site kThunk = { 0x5AEFB0, { 0xFF, 0x25, 0x20, 0x70, 0x5B, 0x00 }, 6 };  // jmp [5B7020h] (DirectSoundCreate8)
    SndPatch p;
    if (!g_sdvOn) {
        Log("sound: audio device: off ([Sound] AudioDevice=0): the game's own Windows' default at the start; no Audio Device row values");
        return;
    }
    if (!SiteOk(&kAround) || !SiteOk(&kThunk)) {
        const BYTE *b = (const BYTE *)0x40C10C;
        Log("sound: audio device: 0040C10C is not the GOG v7 code (%02X %02X %02X %02X %02X; another mod?): the game opens Windows' default "
            "at the start; the Audio Device row still moves the sound%s", b[0], b[1], b[2], b[3], b[4], g_sdfOn ? " live" : " (no: FollowDevice=0)");
        return;
    }
    SndCall(&p, 0x40C10C, 0xE8, SdvCreate8, 5, kCall);
    g_sdvSiteOn = SndApplySet(&p, 1, "audio device (0040C10C)");
    if (g_sdvSiteOn) {
        char gs[48] = "";
        if (g_sdvHave) SdfFmtGuid(&g_sdvGuid, gs, sizeof gs);
        Log("sound: audio device: the start's DirectSoundCreate8 0040C10C in: %s%s%s%s; following the device live %s", g_sdvHave ? "your Audio Device \"" : "Default (Windows' default)",
            g_sdvHave ? (g_sdvName[0] ? g_sdvName : "?") : "", g_sdvHave ? "\" " : "", gs,
            g_sdfOn ? "on ([Sound] FollowDevice=1)" : "off ([Sound] FollowDevice=0: a restart moves the sound)");
    }
}

// ---------------------------------------------------------------- the list (the watch thread: COM, MTA)
static const SdPropKey kSdpEpGuid = { { 0x1DA5D803, 0xD492, 0x4EDD, { 0x8C, 0x23, 0xE0, 0xC0, 0xFF, 0xEE, 0x7F, 0x0E } }, 4 };  // PKEY_AudioEndpoint_GUID
static void SdvRefresh(void *en)
{
    SdvDev tmp[SDV_DEVS];
    WCHAR def[SDV_ID];
    void *coll = NULL, *dev = NULL;
    UINT nd = 0, d;
    int n = 0, i, more = 0;
    static unsigned s_hash;
    static LONG s_q;
    unsigned h = 2166136261u;
    def[0] = 0;
    if (SUCCEEDED(((SdEnumEp_t)SND_VTC(en, 3))(en, 0 /*eRender*/, 1 /*DEVICE_STATE_ACTIVE*/, &coll)) && coll) {
        if (FAILED(((SdCount_t)SND_VTC(coll, 3))(coll, &nd))) nd = 0;
        for (d = 0; d < nd && d < 32; ++d) {
            void *ps = NULL;
            WCHAR *id = NULL;
            SdPropVar pv;
            dev = NULL;
            if (FAILED(((SdItem_t)SND_VTC(coll, 4))(coll, d, &dev)) || !dev) continue;
            if (n >= SDV_DEVS) {
                ++more;
                ((SndRel_t)SND_VTC(dev, 2))(dev);
                continue;
            }
            memset(&tmp[n], 0, sizeof tmp[n]);
            strcpy_s(tmp[n].name, sizeof tmp[n].name, "?");
            if (SUCCEEDED(((SdGetId_t)SND_VTC(dev, 5))(dev, &id)) && id) {
                wcsncpy_s(tmp[n].id, SDV_ID, id, _TRUNCATE);
                g_sdCoFree(id);
            }
            if (SUCCEEDED(((SdOpenProps_t)SND_VTC(dev, 4))(dev, 0 /*STGM_READ*/, &ps)) && ps) {
                memset(&pv, 0, sizeof pv);
                if (SUCCEEDED(((SdGetValue_t)SND_VTC(ps, 5))(ps, &kSdFriendlyName, &pv)) && pv.vt == 31 && pv.v.pwsz)
                    SndDevNameAscii((const unsigned short *)pv.v.pwsz, tmp[n].name, sizeof tmp[n].name);
                if (g_sdPvClear) g_sdPvClear(&pv);
                memset(&pv, 0, sizeof pv);
                if (SUCCEEDED(((SdGetValue_t)SND_VTC(ps, 5))(ps, &kSdpEpGuid, &pv)) && pv.vt == 31 && pv.v.pwsz)
                    tmp[n].hasGuid = SdfParseGuidW(pv.v.pwsz, &tmp[n].guid);
                if (g_sdPvClear) g_sdPvClear(&pv);
                ((SndRel_t)SND_VTC(ps, 2))(ps);
            }
            if (!tmp[n].hasGuid) tmp[n].hasGuid = SdfGuidFromId(tmp[n].id, &tmp[n].guid);
            ((SndRel_t)SND_VTC(dev, 2))(dev);
            if (tmp[n].id[0]) ++n;
        }
        ((SndRel_t)SND_VTC(coll, 2))(coll);
    }
    dev = NULL;
    if (SUCCEEDED(((SdDefault_t)SND_VTC(en, 4))(en, 0, 0, &dev)) && dev) {
        WCHAR *id = NULL;
        if (SUCCEEDED(((SdGetId_t)SND_VTC(dev, 5))(dev, &id)) && id) {
            wcsncpy_s(def, SDV_ID, id, _TRUNCATE);
            g_sdCoFree(id);
        }
        ((SndRel_t)SND_VTC(dev, 2))(dev);
    }
    SdvShortAll(tmp, n);
    EnterCriticalSection(&g_sdCs);
    memcpy(g_sdvList, tmp, sizeof(SdvDev) * n);
    g_sdvN = n;
    wcscpy_s(g_sdvDefId, SDV_ID, def);
    LeaveCriticalSection(&g_sdCs);
    InterlockedIncrement(&g_sdvSeq);
    for (i = 0; i < n; ++i) {
        const char *p;
        for (p = tmp[i].name; *p; ++p) h = (h ^ (BYTE)*p) * 16777619u;
        h = (h ^ (unsigned)tmp[i].hasGuid ^ (unsigned)(!_wcsicmp(tmp[i].id, def) ? 0x55 : 0)) * 16777619u;
    }
    if (h != s_hash && LogQuota(&s_q, 30)) {  // the list when it changes (30 lines a session)
        char line[900];
        int len;
        s_hash = h;
        len = sprintf_s(line, sizeof line, "sound: audio device: %d output device(s)%s:", n, more ? " (more not listed)" : "");
        for (i = 0; i < n && len < (int)sizeof line - 160; ++i)
            len += sprintf_s(line + len, sizeof line - len, "%s \"%s\" = %s%s", i ? ";" : "", tmp[i].shortName, tmp[i].name,
                             !_wcsicmp(tmp[i].id, def) ? " (Windows' default)" : "");
        Log("%s", line);
    }
}

// ---------------------------------------------------------------- the row (Sound > Audio Device)
static const SdvDev *SdvDevOfItem(int k)
{
    return k >= 0 && k < g_sdvItemN && g_sdvItems[k].kind == SDV_PRESENT && g_sdvItems[k].dev >= 0 && g_sdvItems[k].dev < g_sdvMineN
               ? &g_sdvMine[g_sdvItems[k].dev] : NULL;
}
static void SdvTexts(void)  // the values and the current value's line (the game thread)
{
    char t[192];
    int k;
    g_sdvItemN = SdvRowBuild(g_sdvMine, g_sdvMineN, g_sdvHave, &g_sdvGuid, g_sdvName, g_sdvItems, &g_sdvCur);
    Encode(g_txtSdv[SDVM_L], sizeof g_txtSdv[0], OLW_SOUND_AUDIO_DEVICE_L);
    for (k = 0; k < SDV_MAX; ++k) {
        g_sdvIds[k] = SDVM_BASE + SDVM_V0 + k;
        Encode(g_txtSdv[SDVM_V0 + k], sizeof g_txtSdv[0], k == 0 ? OLW_SOUND_AUDIO_DEVICE_V_DEFAULT : k < g_sdvItemN ? g_sdvItems[k].shortName : "");
    }
    if (!g_sdvOn) {
        strcpy_s(t, sizeof t, OLW_OFF_SESSION);
    } else if (g_sdvItems[g_sdvCur].kind == SDV_DEFAULT) {
        int i, d = -1;
        for (i = 0; i < g_sdvMineN; ++i)
            if (g_sdvMineDef[0] && !_wcsicmp(g_sdvMine[i].id, g_sdvMineDef)) d = i;
        if (!g_sdfOn) strcpy_s(t, sizeof t, OLW_SNDDEV_START);
        else if (d >= 0) sprintf_s(t, sizeof t, OLW_SNDDEV_NOW, g_sdvMine[d].shortName);
        else strcpy_s(t, sizeof t, OLW_SOUND_AUDIO_DEVICE_VD_DEFAULT);
    } else if (g_sdvItems[g_sdvCur].kind == SDV_ABSENT) {
        sprintf_s(t, sizeof t, OLW_SNDDEV_ABSENT, g_sdvItems[g_sdvCur].shortName);
    } else {
        const SdvDev *dv = SdvDevOfItem(g_sdvCur);
        if (!g_sdfOn) sprintf_s(t, sizeof t, OLW_SNDDEV_NEXT, g_sdvItems[g_sdvCur].shortName);
        else if (g_sdf.gaveUp && dv && _wcsicmp(dv->id, g_sdfCurId)) sprintf_s(t, sizeof t, OLW_SNDDEV_FAILED, g_sdvItems[g_sdvCur].shortName);
        else SdvLineFull(g_sdvItems[g_sdvCur].shortName, dv ? dv->name : "?", t, sizeof t);
    }
    t[SDV_LINE] = 0;
    Encode(g_txtSdv[SDVM_D], sizeof g_txtSdv[0], t);
}
static void SdvSetChoice(int have, const GUID *g, const char *name, const char *why)
{
    char was[SDV_NAME], gs[48] = "";
    const int changed = have != g_sdvHave || (have && memcmp(g, &g_sdvGuid, sizeof(GUID)));
    strcpy_s(was, sizeof was, g_sdvHave ? (g_sdvName[0] ? g_sdvName : "?") : "Default");
    g_sdvHave = have;
    if (have) g_sdvGuid = *g, strcpy_s(g_sdvName, sizeof g_sdvName, name ? name : "");
    SdvTexts();
    if (!changed) return;
    SdvIniWrite();
    if (have) SdfFmtGuid(g, gs, sizeof gs);
    Log("sound: audio device: \"%s\" -> \"%s\"%s%s (%s): %s", was, have ? g_sdvName : "Default", gs[0] ? " " : "", gs, why,
        !g_sdfOn ? "used from the next start ([Sound] FollowDevice=0)" : "the sound moves there in a moment");
    SdfEvent(&g_sdf, GetTickCount(), SDF_PICK_SETTLE, 0, 1);  // v3.61 SD361: a pick: at once (0.25 s; the minimum gap waived)
}
static int __cdecl SdvGet(void) { return (unsigned)g_sdvCur < (unsigned)g_sdvItemN ? g_sdvCur : 0; }
static int __cdecl SdvDesc(void) { return SDVM_BASE + SDVM_D; }
static int __cdecl SdvIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;  // (the record's count is the most values: SDV_MAX; the list's own count steps)
    if (!g_sdvOn) return 0;
    v = StepValue(SdvGet(), g_sdvItemN);
    if (v < 0 || v == g_sdvCur) return 0;
    if (g_sdvItems[v].kind == SDV_DEFAULT) {
        SdvSetChoice(0, NULL, NULL, "Options");
    } else if (g_sdvItems[v].kind == SDV_PRESENT) {
        const SdvDev *dv = SdvDevOfItem(v);
        if (dv && dv->hasGuid) SdvSetChoice(1, &dv->guid, dv->name, "Options");
    }  // (SDV_ABSENT is only ever the current choice: stepping lands on the others)
    return 0;
}
static int SdvChanged(void)
{
    return g_snapSdvHave >= 0 && (g_sdvHave != g_snapSdvHave || (g_sdvHave && memcmp(&g_sdvGuid, &g_snapSdvGuid, sizeof(GUID))));
}
static void SdvSnapshot(void)
{
    g_snapSdvHave = g_sdvHave, g_snapSdvGuid = g_sdvGuid;
    strcpy_s(g_snapSdvName, sizeof g_snapSdvName, g_sdvName);
}
static void SdvDiscard(void)
{
    if (SdvChanged()) SdvSetChoice(g_snapSdvHave, &g_snapSdvGuid, g_snapSdvName, "Options discarded");
}

// ---------------------------------------------------------------- making the game's sound again on another device
typedef struct { signed char req, layer, music, plays; float minD, maxD; } SdfOwn;  // a slot's request layer
typedef struct { int copy, refill, standin, idle, play, rev, fails; } SdfCount;
static void SdfOwners(SdfOwn *own)
{
    int n = *(volatile int *)(SDF_MGR + 0x7E2198), i, j;  // gSndMgr.nReq; req[60] at +0x7DE598, 0x100 each
    for (i = 0; i < 60; ++i) own[i].req = -1, own[i].plays = 0, own[i].music = 0;
    if (n < 0 || n > 60) n = 0;
    for (i = 0; i < n; ++i) {
        const BYTE *const r = SDF_MGR + 0x7DE598 + 0x100 * i;
        const int cnt = *(const int *)(r + 0x84), id = *(const int *)(r + 0x64), paused = *(const int *)(r + 0x3C);
        if (cnt <= 0 || cnt > 6) continue;
        for (j = 0; j < cnt; ++j) {
            const int st = (signed char)r[j], v = *(const int *)(r + 8 + 4 * j);
            if ((st == 1 || st == 3 || st == 4 || st == 5) && v >= 0 && v < 60 && own[v].req < 0) {
                own[v].req = (signed char)i, own[v].layer = (signed char)j;
                own[v].music = id >= 0xA7F8 && id <= 0xA7FE;  // FrameUpdate 0x410B10: these ids refill from the seq*.pac data
                own[v].plays = (signed char)SdfSlotPlays(st, paused);
                own[v].minD = *(const float *)(r + 0xE4), own[v].maxD = *(const float *)(r + 0xE8);  // SndReq.params (Play3D's distances)
            }
        }
    }
}
static SIZE_T SdfBlock(const void *p)  // a VirtualAlloc block's size from its base (0 = not one)
{
    MEMORY_BASIC_INFORMATION m;
    if (!p || !VirtualQuery(p, &m, sizeof m) || m.AllocationBase != p || m.State != MEM_COMMIT) return 0;
    return m.RegionSize;
}
static void SdfRel(void *o)
{
    if (!o) return;
    __try {
        ((SndRel_t)SND_VTC(o, 2))(o);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void SdfStopRel(void *b)
{
    if (!b) return;
    __try {
        ((SdfNone_t)SND_VTC(b, 18))(b);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    SdfRel(b);
}
// the old buffer's flags and format (1 = both read); a dead device's buffer usually still answers these
static int SdfOldDesc(void *old, DWORD *flags, BYTE *fmt /* 64 */, int *fmtOk)
{
    DWORD caps[5] = { sizeof caps, 0, 0, 0, 0 }, w = 0;
    int ok = 0;
    *fmtOk = 0;
    __try {
        ok = SUCCEEDED(((SndCaps_t)SND_VTC(old, 3))(old, caps));
        *fmtOk = SUCCEEDED(((SdfFmt_t)SND_VTC(old, 5))(old, fmt, 64, &w)) && ((SndWfx *)fmt)->tag == 1 && ((SndWfx *)fmt)->ch &&
                 ((SndWfx *)fmt)->rate && ((SndWfx *)fmt)->align;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0, *fmtOk = 0;
    }
    *flags = caps[1];
    if (*fmtOk) ((SndWfx *)fmt)->cb = 0;
    return ok;
}
// the format from the pack's own WAV header when the old buffer does not say (the entry whose end is the slot's end):
// Play2D / Play3D take the request's rate (SndReq +0xA4 + 4 layer), PlayMusic the header's own
static int SdfFmtFromPack(const SdfOwn *o, unsigned end, BYTE *fmt /* 64 */)
{
    const BYTE *const src = o->req < 0 ? NULL : *(BYTE *const volatile *)(SND_PACK + (o->music ? 0x10F0 : 0x10EC));
    const SIZE_T size = SdfBlock(src);
    const BYTE *const tab = SND_PACK + (o->music ? 0x10A4 : 0);  // {offset, size, loop} x 6 (seq*.pac) / x 355 (sound.pac)
    const int n = o->music ? 6 : 0x163;
    SndWfx *const w = (SndWfx *)fmt;
    int k;
    if (!src || !size) return 0;
    for (k = 0; k < n; ++k) {
        const unsigned off = *(const unsigned *)(tab + 12 * k), sz = *(const unsigned *)(tab + 12 * k + 4);
        if (sz >= 0x2C && off + sz == end && (SIZE_T)off + 0x2C <= size) {
            const BYTE *const h = src + off;
            memset(fmt, 0, 64);
            w->tag = 1, w->ch = (WORD)(h[0x16] | h[0x17] << 8), w->align = (WORD)(h[0x20] | h[0x21] << 8);
            w->bits = (WORD)(h[0x22] | h[0x23] << 8);
            if (o->music) w->rate = h[0x18] | h[0x19] << 8 | h[0x1A] << 16 | (DWORD)h[0x1B] << 24;
            else w->rate = (DWORD)*(const int *)(SDF_MGR + 0x7DE598 + 0x100 * o->req + 0xA4 + 4 * o->layer);
            w->bps = w->ch * w->rate * 2;
            return w->ch >= 1 && w->ch <= 2 && w->rate >= 1000 && w->rate <= 192000 && w->align && w->bits == 16;
        }
    }
    return 0;
}
static void *SdfNewBuf(void *nds, DWORD flags, DWORD bytes, const void *wfx, HRESULT *hr)
{
    SndDesc d;
    void *tmp = NULL, *b8 = NULL;
    memset(&d, 0, sizeof d);
    d.size = sizeof d, d.flags = flags, d.bytes = bytes, d.wfx = (SndWfx *)wfx;
    if (flags & 0x10) d.alg = *(const GUID *)0x5D2284;  // Play3D's algorithm (exe 0x5D2284: {C2413342-...}, HRTF light)
    *hr = E_UNEXPECTED;
    __try {
        *hr = ((SndCreate_t)SND_VTC(nds, 3))(nds, &d, &tmp, NULL);
        if (SUCCEEDED(*hr) && tmp) {
            *hr = ((SndQi_t)SND_VTC(tmp, 0))(tmp, &kSndIidBuf8, &b8);
            ((SndRel_t)SND_VTC(tmp, 2))(tmp);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *hr = E_UNEXPECTED, b8 = NULL;
    }
    if (FAILED(*hr) && b8) SdfRel(b8), b8 = NULL;
    return b8;
}
// the old buffer's bytes into the new one (the old device still answers: a default change); *play = its play cursor
static int SdfCopy(void *old, void *nb, DWORD bytes, DWORD *play)
{
    void *a1 = NULL, *a2 = NULL, *b1 = NULL, *b2 = NULL;
    DWORD n1 = 0, n2 = 0, m1 = 0, m2 = 0, wr = 0;
    int ok = 0;
    if (SdbIs(old)) return 0;  // a stand-in holds nothing
    __try {
        if (SUCCEEDED(((SdfPos_t)SND_VTC(old, 4))(old, play, &wr)) && *play < bytes &&
            SUCCEEDED(((SndLock_t)SND_VTC(old, 11))(old, 0, bytes, &a1, &n1, &a2, &n2, 0))) {
            if (a1 && n1 == bytes && SUCCEEDED(((SndLock_t)SND_VTC(nb, 11))(nb, 0, bytes, &b1, &m1, &b2, &m2, 0))) {
                if (b1 && m1 == bytes) memcpy(b1, a1, bytes), ok = 1;
                ((SndUnlock_t)SND_VTC(nb, 19))(nb, b1, m1, b2, m2);
            }
            ((SndUnlock_t)SND_VTC(old, 19))(old, a1, n1, a2, n2);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
    }
    return ok;
}
// volume, pan (and frequency) of the old buffer onto the new one (values a dead buffer keeps); 3D parameters too
static void SdfParams(void *old, void *nb, DWORD flags)
{
    LONG v;
    __try {
        if (SUCCEEDED(((SdfGetL_t)SND_VTC(old, 6))(old, &v))) ((SdfSetL_t)SND_VTC(nb, 15))(nb, v);
        if ((flags & 0x40) && SUCCEEDED(((SdfGetL_t)SND_VTC(old, 7))(old, &v))) ((SdfSetL_t)SND_VTC(nb, 16))(nb, v);
        if ((flags & 0x20) && SUCCEEDED(((SdfGetL_t)SND_VTC(old, 8))(old, &v))) ((SdfSetL_t)SND_VTC(nb, 17))(nb, v);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void *Sdf3D(void *nb, void *old3d, const BYTE *slot, const SdfOwn *o)
{
    void *n3 = NULL;
    Sdb3D p;
    int got = 0;
    __try {
        if (FAILED(((SndQi_t)SND_VTC(nb, 0))(nb, (const GUID *)0x5D22A4, &n3)) || !n3) return NULL;  // IID_IDirectSound3DBuffer (exe)
        memset(&p, 0, sizeof p);
        p.size = sizeof p;
        if (old3d && SUCCEEDED(((Sdf3All_t)SND_VTC(old3d, 3))(old3d, &p))) got = SUCCEEDED(((Sdf3SetAll_t)SND_VTC(n3, 12))(n3, &p, 1));
        if (!got) {  // Play3D's own: the distances of its request, the slot's last position, no velocity (DS3D_DEFERRED)
            const float *pos = (const float *)(slot + 8);
            if (o && o->req >= 0 && o->minD > 0.0f && o->maxD > 0.0f) {
                ((SdfSetF_t)SND_VTC(n3, 17))(n3, o->minD, 1);
                ((SdfSetF_t)SND_VTC(n3, 16))(n3, o->maxD, 1);
            }
            ((Sdf3Set3_t)SND_VTC(n3, 19))(n3, pos[0], pos[1], pos[2], 1);
            ((Sdf3Set3_t)SND_VTC(n3, 20))(n3, 0.0f, 0.0f, 0.0f, 1);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return n3;
}
static void SdfRevSetNow(void *rv)  // v3.119.0 REVSTR: the area's preset as it stands now, on an echo that is there already
{
    int env = *(volatile int *)(SND_PACK + 0x2008);
    if (env < 0 || env > 11) env = 0;
    __try {
        ((SdfRevSet_t)SND_VTC(rv, 3))(rv, (const void *)(ULONG_PTR)(0x601818 + 16 * env));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void *SdfReverb(void *nb)  // the Waves Reverb with the area's preset (Play2D / Play3D: SetFX, GetObjectInPath, D_00601818[env])
{
    SndFxDesc fx;
    DWORD res = 0;
    void *rv = NULL;
    int env = *(volatile int *)(SND_PACK + 0x2008);
    if (env < 0 || env > 11) env = 0;
    memset(&fx, 0, sizeof fx);
    fx.size = sizeof fx, fx.cls = kSndFxReverb;
    __try {
        if (SUCCEEDED(((SndSetFx_t)SND_VTC(nb, 21))(nb, 1, &fx, &res)) && (res & 3)) {
            if (SUCCEEDED(((SndGetObj_t)SND_VTC(nb, 23))(nb, &kSndFxReverb, 0, &kSndIidReverb, &rv)) && rv)
                ((SdfRevSet_t)SND_VTC(rv, 3))(rv, (const void *)(ULONG_PTR)(0x601818 + 16 * env));
        } else {
            ((SndSetFx_t)SND_VTC(nb, 21))(nb, 0, NULL, NULL);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        rv = NULL;
    }
    return rv;
}
static DWORD SdfFocus(int site) { return g_sndBgOn && *SndBgAt(site) ? SND_DSBCAPS_GLOBALFOCUS : 0; }
// the play cursor where the game's quarter state expects it (also for a paused one: Resume plays it from there); played when
// its request plays
static void SdfPlayAt(void *b, DWORD pos, int play)
{
    __try {
        ((SdfSetPos_t)SND_VTC(b, 13))(b, pos);
        if (play) ((SndPlay_t)SND_VTC(b, 12))(b, 0, 0, 1);  // DSBPLAY_LOOPING, as every game buffer
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
// one SndPack slot onto the new device (the slot's state written only when its new buffer is whole)
// v3.119.0 SND3119: rev -1 = the effect as the old buffer has it (the follow); 0 / 1 = Room Reverb changed: the same buffer again
// without / with it, on the same device (SdfRevAgain); when that fails the old one plays on
static void SdfMoveSlot(void *nds, int i, const SdfOwn *o, SdfCount *c, int rev)
{
    BYTE *const s = SDF_SLOT(i);
    void *const old = *(void *volatile *)(s + 4), *const old3d = *(void *volatile *)(s + 0x38), *const oldRev = *(void *volatile *)(s + 0x3C);
    BYTE fmt[64];
    DWORD flags = 0, play = 0;
    int capsOk, fmtOk, mode = 0;  // 1 copied, 2 refilled
    void *nb = NULL, *n3 = NULL, *nr = NULL;
    HRESULT hr = S_OK;
    SdfSlotSt st;
    if (!old || (rev >= 0 && (!s[0] || SdbIs(old)))) return;
    memset(fmt, 0, sizeof fmt);
    capsOk = SdfOldDesc(old, &flags, fmt, &fmtOk);
    if (!s[0]) {  // idle: a stand-in in its place (the next Play2D / Play3D / PlayMusic into this slot releases it)
        SdbDesc d;
        if (SdbIs(old)) return;  // already one
        memset(&d, 0, sizeof d);
        d.size = sizeof d, d.flags = capsOk ? flags : 0x80, d.bytes = SDF_BUFBYTES, d.wfx = fmtOk ? (const SdbWfx *)fmt : NULL;
        nb = SdbMake(&d);
        if (!nb) return;  // v3.60 V360-002: never a NULL in a game slot (SdbMake falls back to the shared spare; kept as a guard: the old buffer stays)
        if (old3d) ((SndQi_t)SND_VTC(nb, 0))(nb, &kSdbIid3D, &n3);
        *(void *volatile *)(s + 4) = nb, *(void *volatile *)(s + 0x38) = n3, *(void *volatile *)(s + 0x3C) = NULL;
        SdfRel(oldRev), SdfRel(old3d), SdfStopRel(old);
        ++c->idle;
        return;
    }
    memcpy(&st.rd, s + 0x28, 4), memcpy(&st.loopStart, s + 0x2C, 4), memcpy(&st.end, s + 0x30, 4), memcpy(&st.loop, s + 0x34, 4);
    memcpy(st.qstate, s + 0x20, 4);
    if (!fmtOk) fmtOk = SdfFmtFromPack(o, st.end, fmt);
    flags = SdfCreateFlags(capsOk, flags, old3d != NULL, oldRev != NULL);
    if (!capsOk) flags |= SdfFocus(old3d ? 1 : o->music ? 2 : 0);
    if (rev >= 0) flags = (flags & ~0x200u) | (rev ? 0x200u : 0u);  // DSBCAPS_CTRLFX: only a buffer made with it takes an effect
    if (fmtOk) nb = SdfNewBuf(nds, flags, SDF_BUFBYTES, fmt, &hr);
    if (nb) {
        if (SdfCopy(old, nb, SDF_BUFBYTES, &play)) {
            mode = 1;
        } else {  // filled again from the read position (the source by its request: the music ids read the seq*.pac data)
            const BYTE *const src = o->req < 0 ? NULL : *(BYTE *const volatile *)(SND_PACK + (o->music ? 0x10F0 : 0x10EC));
            void *p1 = NULL, *p2 = NULL;
            DWORD n1 = 0, n2 = 0;
            if (src && SdfSlotOk(&st, SdfBlock(src))) {
                __try {
                    if (SUCCEEDED(((SndLock_t)SND_VTC(nb, 11))(nb, 0, SDF_BUFBYTES, &p1, &n1, &p2, &n2, 0))) {
                        if (p1 && n1 == SDF_BUFBYTES) SdfRefill((BYTE *)p1, src, &st), mode = 2;
                        ((SndUnlock_t)SND_VTC(nb, 19))(nb, p1, n1, p2, n2);
                    }
                } __except (EXCEPTION_EXECUTE_HANDLER) {
                    mode = 0;
                }
            }
        }
        if (!mode) SdfRel(nb), nb = NULL;
    }
    if (!nb && rev >= 0) {  // (the old buffer is whole: it plays on as it was)
        ++c->fails;
        return;
    }
    if (!nb) {  // a stand-in: silent, its cursor moves at the format's rate, so the game ends the sound as it would
        SdbDesc d;
        memset(&d, 0, sizeof d);
        d.size = sizeof d, d.flags = flags, d.bytes = SDF_BUFBYTES, d.wfx = fmtOk ? (const SdbWfx *)fmt : NULL;
        nb = SdbMake(&d);
        if (!nb) {  // v3.60 V360-002: never a NULL in a game slot (SdbMake falls back to the shared spare; kept as a guard: the old buffer stays)
            ++c->fails;
            return;
        }
        if (old3d) ((SndQi_t)SND_VTC(nb, 0))(nb, &kSdbIid3D, &n3);
        ++c->standin, ++c->fails;
    } else {
        SdfParams(old, nb, flags);
        if (old3d) n3 = Sdf3D(nb, old3d, s, o);
        if (rev < 0 ? oldRev != NULL : rev) nr = SdfReverb(nb), c->rev += nr != NULL;
        if (rev > 0 && !nr) {  // (the echo was refused: the new buffer would be the old one again: it plays on)
            SdfRel(n3), SdfRel(nb);
            ++c->fails;
            return;
        }
        if (mode == 1) ++c->copy;
        else ++c->refill;
    }
    // the swap: the game's next call on this slot meets the new buffer
    *(void *volatile *)(s + 4) = nb, *(void *volatile *)(s + 0x38) = n3, *(void *volatile *)(s + 0x3C) = nr;
    SndKeptMoved(i, old, nb);  // v3.119.0 SND3119: the game's own volume stays known for it
    if (mode == 2) {
        memcpy(s + 0x28, &st.rd, 4), memcpy(s + 0x20, st.qstate, 4);
        s[0x24] = 0;  // the next quarter to refill: 0, as after Play2D
        play = 0;
    }
    SdfPlayAt(nb, mode ? play : 0, o->req >= 0 && o->plays);  // (no request holds it: not played; the game never updates such a slot)
    c->play += o->req >= 0 && o->plays;
    SdfRel(oldRev), SdfRel(old3d), SdfStopRel(old);
}
// v3.119.0 SND3119: Room Reverb changed: the effect goes only onto a buffer made for it (DSBCAPS_CTRLFX) that does not play, so each
// playing sound that has it (or should) gets its buffer again, from the same place on, by the follow's own steps; the game's
// thread, the frame end. Music, menu sounds and streams never have it. The listener's commit puts the new 3D buffers in place.
static void *g_sdfRevAsked[60];  // the buffer of a flat sound whose call asked for the echo, made dry by Off: On gives it back while it plays
static int SdfRevAgain(SdfCount *c)
{
    SdfOwn own[60];
    int i, n = 0;
    memset(c, 0, sizeof *c);
    if (!SND_HAVE || !SND_DEV) return 0;
    SdfOwners(own);
    for (i = 0; i < 60; ++i) {
        const BYTE *const s = SDF_SLOT(i);
        int want, flat = 0;
        if (!s[0] || own[i].req < 0) continue;
        {
            BYTE *const r = SDF_MGR + 0x7DE598 + 0x100 * own[i].req;  // SndReq: +0xF4 the sound's class, +0xF8 "2D with the effect"
            const int is3d = *(void *volatile *)(s + 0x38) != NULL;
            if (!is3d && !own[i].music) flat = SndRevFlat(*(const int *)(r + 0xF4), r[0xF8], g_sdfRevAsked[i] == *(void *volatile *)(s + 4));
            want = SndRevWant(g_sndCpuClass, own[i].music, is3d, flat);
            if (!is3d && !own[i].music) r[0xF8] = (BYTE)want;  // as SoundPlayRequest sets it: a restart of this sound keeps to it
        }
        if (want == (*(void *volatile *)(s + 0x3C) != NULL)) {
            if (want) SdfRevSetNow(*(void *volatile *)(s + 0x3C)), ++c->rev, ++n;  // v3.119.0 REVSTR: On <-> Strong: its echo's numbers, while it plays
            continue;
        }
        __try {
            SdfMoveSlot(SND_DEV, i, &own[i], c, want);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ++c->fails;
        }
        g_sdfRevAsked[i] = flat && !want ? *(void *volatile *)(s + 4) : NULL;
        ++n;
    }
    if (n && SDF_LISTENER) {
        __try {
            ((SdfNone_t)SND_VTC(SDF_LISTENER, 17))(SDF_LISTENER);  // CommitDeferredSettings
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    return n;
}
// one stream channel onto the new device (SndVoice::CreateBuffer's format; the copied quarters from its own pcm)
static void SdfMoveStream(void *nds, int r, SdfCount *c)
{
    BYTE *const ch = SDF_CH(r);
    void *const old = *(void *volatile *)(ch + 0x1AC0C4);
    BYTE fmt[64];
    SndWfx w;
    DWORD flags = 0, play = 0;
    int capsOk, fmtOk, ok = 0, plays = 0, k, n;
    void *nb;
    HRESULT hr;
    if (!old) return;
    (void)hr;
    memset(fmt, 0, sizeof fmt);
    capsOk = SdfOldDesc(old, &flags, fmt, &fmtOk);
    memset(&w, 0, sizeof w);
    w.tag = 1, w.ch = *(volatile int *)0x6E8FE4 ? (WORD)*(volatile int *)(ch + 0x5C) : 1;  // SndVoice.mode 0: mono
    w.rate = (DWORD) * (volatile int *)(ch + 0x60), w.bits = 16, w.align = (WORD)(w.ch * 2), w.bps = w.rate * w.align;
    if (w.ch < 1 || w.ch > 2 || w.rate < 1000 || w.rate > 192000) {
        if (!fmtOk) return;  // nothing known: the old buffer stays (it is silent; the stream ends by its own logic)
        memcpy(&w, fmt, sizeof w), w.cb = 0;
    }
    flags = capsOk && (flags & 0x80) ? flags & SDF_DSBCAPS_KEEP & ~0x0000000Cu : 0xC0 | SdfFocus(3);
    nb = SdfNewBuf(nds, flags, SDF_BUFBYTES, &w, &hr);
    if (nb) {
        if (SdfCopy(old, nb, SDF_BUFBYTES, &play)) {
            ok = 2;  // copied
        } else {
            const int m = SdfStreamMask((const char *)(ch + 0x94));
            void *p1 = NULL, *p2 = NULL;
            DWORD n1 = 0, n2 = 0;
            __try {
                if (SUCCEEDED(((SndLock_t)SND_VTC(nb, 11))(nb, 0, SDF_BUFBYTES, &p1, &n1, &p2, &n2, 0))) {
                    if (p1 && n1 == SDF_BUFBYTES) {
                        for (k = 0; k < 4; ++k)
                            if (m & (1 << k)) memcpy((BYTE *)p1 + k * SDF_QUARTER, ch + 0xC4 + k * SDF_QUARTER, SDF_QUARTER);
                            else memset((BYTE *)p1 + k * SDF_QUARTER, 0, SDF_QUARTER);
                        ok = 1;
                    }
                    ((SndUnlock_t)SND_VTC(nb, 19))(nb, p1, n1, p2, n2);
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ok = 0;
            }
            play = (DWORD)(signed char)ch[0xA1] * SDF_QUARTER;  // pq: the oldest quarter in the buffer
            if (play >= SDF_BUFBYTES) play = 0;
        }
        if (!ok) SdfRel(nb), nb = NULL;
    }
    if (!nb) {
        SdbDesc d;
        memset(&d, 0, sizeof d);
        d.size = sizeof d, d.flags = flags, d.bytes = SDF_BUFBYTES, d.wfx = (const SdbWfx *)&w;
        nb = SdbMake(&d);
        if (!nb) {  // v3.60 V360-002: never a NULL in a game slot (SdbMake falls back to the shared spare; kept as a guard: the old buffer stays)
            ++c->fails;
            return;
        }
        ++c->standin, ++c->fails;
    } else {
        SdfParams(old, nb, flags);
        ch[2] = 1;  // dirty: SndVoice::Update applies its volume and pan again
        if (ok == 2) ++c->copy;
        else ++c->refill;
    }
    *(void *volatile *)(ch + 0x1AC0C4) = nb;
    n = *(volatile int *)(SDF_MGR + 0x7DC4D8);  // gSndMgr.nRec; rec[4] at +0x7DC338, 0x68 each: state +0, voice +1
    for (k = 0; k < n && k < 4; ++k) {
        const BYTE *const rc = SDF_MGR + 0x7DC338 + 0x68 * k;
        if ((signed char)rc[1] == r && rc[0] == 1) plays = 1;  // state 1: playing (2 = paused: Resume plays it)
    }
    SdfPlayAt(nb, play, plays);
    c->play += plays;
    SdfStopRel(old);
}
static int SdfStreamStarting(void)
{
    int r;
    for (r = 0; r < 4; ++r)
        if (SDF_CH(r)[0] && (signed char)SDF_CH(r)[1] < 2) return 1;  // active, the header not read (state 0 / 1)
    return 0;
}
static LONG SdfGoneNow(void) { return g_sndGone[0] + g_sndGone[1] + g_sndGone[2] + g_sndGone[3]; }
// v3.61 SD361: the move in two parts. SdfOpen makes the new DirectSound, its cooperative level, the primary with its 3D listener
// and a probe buffer (all or nothing; any thread: the device watch's follow runs it on a thread of its own, SdfPrep, so a slow
// device open no longer stalls the game's frames: v3.60 had up to 640 ms on the game thread). SdfMove, on the game thread at
// the frame end, moves the game's buffers onto it and swaps the pointers. SdfSwitch = both on the game thread (FollowOpenThread=0,
// or no thread).
static HRESULT SdfOpen(const SdvDev *t, int chosen, void **pnds, void **plis, const char **pstep)
{
    void *nds = NULL, *prim = NULL, *lis = NULL, *probe = NULL;
    const char *step = "DirectSoundCreate8";
    HRESULT hr = E_UNEXPECTED;
    SndDesc d;
    SdbWfx w = { 1, 1, 22050, 44100, 2, 16, 0 };
    int ok = 0;
    __try {  // Default: the game's own NULL (Windows' default, and a per-app device chosen in Windows' settings); the Audio Device by its GUID
        hr = SDV_DSC8(chosen && t->hasGuid ? &t->guid : NULL, &nds, NULL);
        if (SUCCEEDED(hr) && nds) {
            step = "SetCooperativeLevel";
            hr = ((SdfCoop_t)SND_VTC(nds, 6))(nds, (HWND)SDF_HWND, 2 /*DSSCL_PRIORITY*/);
        }
        if (SUCCEEDED(hr) && nds) {
            step = "the primary buffer";
            memset(&d, 0, sizeof d);
            d.size = sizeof d, d.flags = 0x11;  // PRIMARYBUFFER | CTRL3D (0x40C156)
            hr = ((SndCreate_t)SND_VTC(nds, 3))(nds, &d, &prim, NULL);
            if (SUCCEEDED(hr) && prim) {
                step = "the 3D listener";
                hr = ((SndQi_t)SND_VTC(prim, 0))(prim, (const GUID *)0x5D22B4, &lis);  // IID_IDirectSound3DListener (exe)
                ((SndRel_t)SND_VTC(prim, 2))(prim);
                if (SUCCEEDED(hr) && lis) {
                    ((SdfSetF_t)SND_VTC(lis, 15))(lis, 0.7f, 1);  // SetRolloffFactor (0x40C191)
                    ((SdfSetF_t)SND_VTC(lis, 12))(lis, 0.5f, 1);  // SetDopplerFactor (0x40C1A0)
                    hr = ((SdfNone_t)SND_VTC(lis, 17))(lis);      // CommitDeferredSettings
                } else if (SUCCEEDED(hr)) hr = E_NOINTERFACE;
            } else if (SUCCEEDED(hr)) hr = E_POINTER;
        } else if (SUCCEEDED(hr)) hr = E_POINTER;
        if (SUCCEEDED(hr)) {  // a probe: the new device makes and locks a buffer
            void *p1 = NULL, *p2 = NULL;
            DWORD n1 = 0, n2 = 0;
            step = "a probe buffer";
            probe = SdfNewBuf(nds, 0x80, 4096, &w, &hr);
            if (probe && SUCCEEDED(hr = ((SndLock_t)SND_VTC(probe, 11))(probe, 0, 4096, &p1, &n1, &p2, &n2, 0))) {
                if (p1) memset(p1, 0, n1);
                ((SndUnlock_t)SND_VTC(probe, 19))(probe, p1, n1, p2, n2);
            } else if (SUCCEEDED(hr)) hr = E_FAIL;
            SdfRel(probe);
        }
        ok = SUCCEEDED(hr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        hr = (HRESULT)GetExceptionCode(), ok = 0;
    }
    *pstep = step;
    if (!ok) {  // all or nothing: what was made goes, the game stays on its device
        SdfRel(lis), SdfRel(nds);
        *pnds = *plis = NULL;
        return FAILED(hr) ? hr : E_FAIL;
    }
    *pnds = nds, *plis = lis;
    return S_OK;
}
// the game thread: an open that failed (the game stays on its device)
static void SdfOpenFailed(const SdvDev *t, HRESULT hr, const char *step, const char *why)
{
    static LONG s_qf;
    ++g_sdfFails;
    if (!LogQuota(&s_qf, 40)) return;  // (the close's count line has them all)
    if (g_sdf.attempts + 1 >= SDF_TRIES)
        LogAnomaly("sound", "follow: DirectSound could not be made on \"%s\" (%s, hr %08lX; %s): the game's sound stays where it was; "
                   "given up after %d attempts until the next device change", t->name, step, (unsigned long)hr, why, SDF_TRIES);
    else
        Log("sound: follow: DirectSound could not be made on \"%s\" (%s, hr %08lX; %s): the game's sound stays where it was; again in "
            "%lu s (attempt %d of %d)", t->name, step, (unsigned long)hr, why, (unsigned long)((SDF_BACKOFF << g_sdf.attempts) / 1000),
            g_sdf.attempts + 1, SDF_TRIES);
}
// the game thread, at the frame end: the game's buffers onto nds (opened by SdfOpen in openMs), the pointers swapped, the old
// objects released; offThread = the open ran on SdfPrep's thread. Always 1 (the game's sound is on t now).
static int SdfMove(const SdvDev *t, int chosen, const char *why, void *nds, void *lis, DWORD openMs, int offThread)
{
    void *oldDs, *oldLis, *oldKeep;
    const DWORD t0 = GetTickCount();
    SdfOwn own[60];
    void *oldBuf[64];
    SdfCount c;
    int i;
    InterlockedExchange(&g_sdfDead, 0);  // a device event during the move marks the new one again
    // the buffers (each its own: a buffer that cannot be made is a stand-in), then the pointers, then the old objects
    memset(&c, 0, sizeof c);
    SdfOwners(own);
    for (i = 0; i < 60; ++i) oldBuf[i] = *(void *volatile *)(SDF_SLOT(i) + 4);
    for (i = 0; i < 4; ++i) oldBuf[60 + i] = *(void *volatile *)(SDF_CH(i) + 0x1AC0C4);
    for (i = 0; i < 60; ++i) {
        __try {
            SdfMoveSlot(nds, i, &own[i], &c, -1);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ++c.fails;
        }
    }
    for (i = 0; i < 4; ++i) {
        __try {
            SdfMoveStream(nds, i, &c);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ++c.fails;
        }
    }
    for (i = 0; i < 64; ++i) {  // a buffer a fault left on the old device: a stand-in in its place (never a pointer into it)
        BYTE *const at = i < 60 ? SDF_SLOT(i) + 4 : SDF_CH(i - 60) + 0x1AC0C4;
        if (oldBuf[i] && !SdbIs(oldBuf[i]) && *(void *volatile *)at == oldBuf[i]) {
            void *const sb = SdbMake(NULL);
            if (!sb) continue;  // v3.60 V360-002: never a NULL in a game slot (SdbMake falls back to the shared spare; kept as a guard: the old buffer stays)
            *(void *volatile *)at = sb;
            if (i < 60) *(void *volatile *)(at + 0x34) = NULL, *(void *volatile *)(at + 0x38) = NULL;  // its 3D and reverb faces
            ++c.standin, ++c.fails;
        }
    }
    oldDs = SND_DEV, oldLis = SDF_LISTENER, oldKeep = g_sndKeepBuf;
    SND_DEV = nds, SDF_VDEV = nds, SDF_PDEV = nds, SDF_LISTENER = lis;
    g_sndKeepBuf = NULL;
    SdfStopRel(oldKeep);
    SdfRel(oldLis);
    SdfRel(oldDs);
    g_sndKeepHeld = 0;  // the new keep-awake tone plays; SndBgTick stops it again if Mute holds it
    SndKeepStart(nds);
    // the watch thread and the session mute follow the new device
    wcscpy_s(g_sdfCurId, SDV_ID, t->id);
    if (g_sdCsOk) {
        EnterCriticalSection(&g_sdCs);
        wcscpy_s(g_sdGameId, sizeof g_sdGameId / sizeof g_sdGameId[0], t->id);
        LeaveCriticalSection(&g_sdCs);
    }
    g_sdfGoneMark = SdfGoneNow();
    InterlockedExchange(&g_sdfMoved, 1);
    if (g_sdEvt) {
        if (SdfMuteAgain(g_sndSessOn, g_sdAlive != 0, g_sndMuteWant)) InterlockedExchange(&g_sndMuteReq, 1);  // behind other windows: its session muted at once
        SetEvent(g_sdEvt);
    }
    ++g_sdfDone;
    {
        static LONG s_q;
        char back[96] = "", open[96];
        int pick = 0;
        const DWORD t1 = GetTickCount();
        const long lat = SdfTakeLatency(&g_sdf, t1, &pick);  // v3.61 SD361: from Windows' notification (or the pick) to the sound back
        if (lat >= 0) {
            sprintf_s(back, sizeof back, "; the sound back %ld ms after %s", lat, pick ? "your pick" : "Windows' device notification");
            if (lat > g_sdfLatMax) g_sdfLatMax = lat;
        }
        sprintf_s(open, sizeof open, " (the device opened in %lu ms %s)", (unsigned long)openMs,
                  offThread ? "off the game thread" : "on the game thread");  // v3.61 SD361
        if (LogQuota(&s_q, 40))
            Log("sound: follow: the game's sound is on \"%s\" now (%s; %s) after %lu ms%s: %d buffer(s) copied, %d filled again from their "
                "place, %d silent stand-in(s), %d idle slot(s) cleared, %d playing again, %d reverb(s); the listener, the keep-awake tone; "
                "the old device released%s", t->name, chosen ? "your Audio Device" : "Windows' default", why, (unsigned long)(t1 - t0),
                open, c.copy, c.refill, c.standin, c.idle, c.play, c.rev, back);
        if (c.fails && s_q <= 40) LogAnomaly("sound", "follow: %d buffer(s) of the game could not be made on \"%s\": silent stand-ins (they end as the "
                                         "game's own would)", c.fails, t->name);
    }
    return 1;
}
// both parts on the game thread (as v3.60); 1 = the game's sound is on t now
static int SdfSwitch(const SdvDev *t, int chosen, const char *why)
{
    void *nds = NULL, *lis = NULL;
    const char *step = "";
    const DWORD t0 = GetTickCount();
    const HRESULT hr = SdfOpen(t, chosen, &nds, &lis, &step);
    if (FAILED(hr)) {
        SdfOpenFailed(t, hr, step, why);
        return 0;
    }
    return SdfMove(t, chosen, why, nds, lis, GetTickCount() - t0, 0);
}

// ---------------------------------------------------------------- v3.61 SD361: the open on a thread of its own (SdfPrep)
// The game thread starts it when the follow says go (SdfPrepStart), then looks at each frame end (SdfPrepTick): done and still the
// target at a safe moment: SdfMove; no longer wanted: released; failed: the back-off as before. A thread that hangs (a driver
// that never returns) is let go after SDF_PREP_MAX: it releases what it made itself when it returns; until then no other open
// starts (sndfollow_sim.h SdfPrepUse, SdfPrepDone).
typedef struct {
    volatile LONG state;     // SDP_IDLE .. SDP_LET_GO (sndfollow_sim.h)
    SdvDev dev;              // the device being opened
    int chosen;
    const char *why, *step;  // (literals)
    void *nds, *lis;
    HRESULT hr;
    DWORD startAt, doneAt, ms;
} SdfPrepJob;
static SdfPrepJob g_sdp;
static DWORD WINAPI SdfPrepThread(LPVOID unused)
{
    void *nds = NULL, *lis = NULL;
    const char *step = "";
    const DWORD t0 = GetTickCount();
    const HRESULT hr = SdfOpen(&g_sdp.dev, g_sdp.chosen, &nds, &lis, &step);
    (void)unused;
    g_sdp.nds = nds, g_sdp.lis = lis, g_sdp.hr = hr, g_sdp.step = step;
    g_sdp.ms = GetTickCount() - t0, g_sdp.doneAt = GetTickCount();
    if (InterlockedCompareExchange(&g_sdp.state, SDP_DONE, SDP_RUN) != SDP_RUN) {  // let go by the game thread: ours to release
        SdfRel(lis), SdfRel(nds);
        g_sdp.nds = g_sdp.lis = NULL;
        InterlockedExchange(&g_sdp.state, SDP_IDLE);
    }
    return 0;
}
static int SdfPrepStart(const SdvDev *t, int chosen, const char *why)  // 1 = the open runs off the game thread now
{
    HANDLE h;
    if (!g_sdfOpenThread || g_sdp.state != SDP_IDLE) return 0;
    g_sdp.dev = *t, g_sdp.chosen = chosen, g_sdp.why = why;
    g_sdp.nds = g_sdp.lis = NULL, g_sdp.hr = E_PENDING, g_sdp.step = "";
    g_sdp.startAt = GetTickCount();
    InterlockedExchange(&g_sdp.state, SDP_RUN);
    h = CreateThread(NULL, 0, SdfPrepThread, NULL, 0, NULL);
    if (!h) {
        static LONG s_q;
        InterlockedExchange(&g_sdp.state, SDP_IDLE);
        if (LogQuota(&s_q, 3)) Log("sound: follow: no thread for the device open (error %lu): opened on the game thread", GetLastError());
        return 0;
    }
    CloseHandle(h);
    return 1;
}
static void SdfPrepDrop(void)  // a done open no longer wanted: released
{
    SdfRel(g_sdp.lis), SdfRel(g_sdp.nds);
    g_sdp.nds = g_sdp.lis = NULL;
    InterlockedExchange(&g_sdp.state, SDP_IDLE);
}
// the frame end while an open is out: r = SdfStep's answer this frame, target / chosen its target now
static void SdfPrepTick(int r, int target, int chosen, DWORD now)
{
    const LONG st = g_sdp.state;
    static LONG s_q;
    int use, ok;
    if (st == SDP_RUN) {
        if (SdfPrepHung(now - g_sdp.startAt) && InterlockedCompareExchange(&g_sdp.state, SDP_LET_GO, SDP_RUN) == SDP_RUN) {
            if (LogQuota(&s_q, 10))
                LogAnomaly("sound", "follow: opening \"%s\" has not returned after %u s: let go (the thread releases it if it ever returns); "
                           "the game's sound stays where it was", g_sdp.dev.name, SDF_PREP_MAX / 1000);
            ++g_sdfFails;
            SdfResult(&g_sdf, 0, now);
            SdvTexts();
        }
        return;
    }
    if (st != SDP_DONE) return;  // (SDP_LET_GO: the hung thread still owns it)
    if (FAILED(g_sdp.hr)) {
        SdfOpenFailed(&g_sdp.dev, g_sdp.hr, g_sdp.step, g_sdp.why);
        InterlockedExchange(&g_sdp.state, SDP_IDLE);
        SdfResult(&g_sdf, 0, GetTickCount());
        g_sdfSaidGiveUp = 0;
        SdvTexts();
        return;
    }
    use = SdfPrepUse(r, target >= 0 && chosen == g_sdp.chosen && !_wcsicmp(g_sdvMine[target].id, g_sdp.dev.id), now - g_sdp.doneAt);
    if (use == SDP_DROP) {
        SdfPrepDrop();
        return;
    }
    if (use != SDP_USE) return;  // (SDP_KEEP: a moment that is not safe; the next frame)
    ok = SdfMove(&g_sdp.dev, g_sdp.chosen, g_sdp.why, g_sdp.nds, g_sdp.lis, g_sdp.ms, 1);
    g_sdp.nds = g_sdp.lis = NULL;  // the game's now
    InterlockedExchange(&g_sdp.state, SDP_IDLE);
    SdfResult(&g_sdf, ok, GetTickCount());
    g_sdfSaidGiveUp = 0;
    SdvTexts();
}

// ---------------------------------------------------------------- the frame end (SndFrameTick, the game thread)
static void SdfTick(void)
{
    const DWORD now = GetTickCount();
    SdfIn in;
    int target = -1, chosen = 0, r;
    const char *why = "";
    if (!g_sdvOn || !g_sdCsOk) return;
    if (g_sdvSeq != g_sdvMineSeq) {  // a new list from the watch thread
        EnterCriticalSection(&g_sdCs);
        g_sdvMineSeq = g_sdvSeq;
        memcpy(g_sdvMine, g_sdvList, sizeof(SdvDev) * g_sdvN);
        g_sdvMineN = g_sdvN;
        wcscpy_s(g_sdvMineDef, SDV_ID, g_sdvDefId);
        if (!g_sdfCurId[0]) wcscpy_s(g_sdfCurId, SDV_ID, g_sdGameId);  // the device the game started on (the watch thread's start)
        LeaveCriticalSection(&g_sdCs);
        SdvTexts();
    }
    if (InterlockedExchange(&g_sdfEvt, 0))  // v3.61 SD361: + the notification's own time (the time to the sound back counts from it)
        SdfEvent(&g_sdf, now, g_sdfSettle, (DWORD)InterlockedExchange(&g_sdfNoteAt, 0), 0);
    if (!g_sdfOn || !SND_HAVE || !SND_DEV || !g_sdfCurId[0]) return;
    if (SdfGoneNow() != g_sdfGoneMark) InterlockedExchange(&g_sdfDead, 1);  // the guard handed out stand-ins: the device is gone
    target = SdfTarget(g_sdvMine, g_sdvMineN, g_sdvHave, &g_sdvGuid, g_sdvMineDef, &chosen);
    memset(&in, 0, sizeof in);
    in.enabled = 1;
    in.haveTarget = target >= 0;
    in.targetIsCur = target >= 0 && !_wcsicmp(g_sdvMine[target].id, g_sdfCurId);
    in.curDead = g_sdfDead != 0;
    {
        const int starting = SdfStreamStarting();
        if (!starting) g_sdfStreamFrom = now;
        in.safe = SdfSafeNow(QlSoundHeld(), starting, now - g_sdfStreamFrom);
    }
    r = SdfStep(&g_sdf, &in, now);
    if (g_sdp.state != SDP_IDLE) {  // v3.61 SD361: an open is out (its thread): used, kept or dropped at this frame end
        SdfPrepTick(r, target, chosen, now);
        return;
    }
    if (r != SDF_GO) {
        if (g_sdf.gaveUp && !g_sdfSaidGiveUp) g_sdfSaidGiveUp = 1, SdvTexts();
        return;
    }
    why = !in.targetIsCur ? (chosen ? "your Audio Device" : "Windows' default changed") : "the device was gone and is back";
    if (in.curDead && !in.targetIsCur) why = chosen ? "the device was gone; your Audio Device" : "the device was gone; Windows' default";
    if (SdfPrepStart(&g_sdvMine[target], chosen, why)) return;  // v3.61 SD361: the open off the game thread; the move at a later frame end
    r = SdfSwitch(&g_sdvMine[target], chosen, why);
    SdfResult(&g_sdf, r, GetTickCount());
    g_sdfSaidGiveUp = 0;
    SdvTexts();
}
// WM_CLOSE (SndBgExit): the session's count
static void SdfExitLine(void)
{
    if (g_sdfDone || g_sdfFails) {
        char lat[64] = "";
        if (g_sdfLatMax >= 0) sprintf_s(lat, sizeof lat, "; the sound back %ld ms at the longest", g_sdfLatMax);  // v3.61 SD361
        Log("sound: follow: %d device change(s) followed this session, %d attempt(s) failed%s", g_sdfDone, g_sdfFails, lat);
    }
}
