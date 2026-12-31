// ================================================================ v3.52 SND352: Sound (queue item Q1, the sound round)
// Plan: staging/v352_feedback/w1_sound/PLAN.md; research: staging/research_sound/REPORT.md (sections 1.3-1.6, 2, 3, 5); the
// user's answers: questions 3-8 as recommended, stereo speakers (Stereo works: only its pan law is steep).
// - Options > Option 1 > Sound has four values: Mono / Stereo / Headphones / Surround (3D), kept in [Sound] Mode. The game's
//   own Sound byte (cfg+0xC, saved in sh4.sav) stays 0 / 1 / 2 as the game writes it: Mono 0, Stereo and Headphones 1,
//   Surround 2 (the game's Dolby Digital 3D mode). The first start takes the mode from that byte (0 Mono, 1 Stereo, 2
//   Surround). Enter on the row opens the Sound page (Stereo Width, Room Reverb, Night Mode, Back), as Realtime Shadow opens
//   Shadows. Every row applies at once; changed rows are yellow and "No" at the exit puts them back.
// - Stereo pan law: the game's SetPan((pan - 63) * 156) / SetPan(panL * 666) become an equal-power law times Stereo Width
//   (tables, sound_sim.h). Headphones = the same law with the other ear at most 9 dB down. Hidden [Sound] PanLaw=Stock:
//   the game's own law (the two pan sites not patched).
// - Mono = the game's Monaural (no pan) plus a fold of stereo streams (both channels averaged; the stock decoder kept the
//   left one only) and of the seq*.pac music (averaged in the loaded pack, the unfolded copy kept for switching back).
//   Hidden [Sound] MonoFold=0: the game's own Monaural.
// - The Options "No" discard re-applies the Sound mode (the game's discard 0x524320 skips it: the engine kept the last value
//   passed over); the frame end also re-applies it whenever the engine's mode [0x13D6658] differs from the Sound byte.
// - Room Reverb: the four sound reads of the CPU class [0xED4F40] (0 in the GOG build: its CheckSpec test is jumped over at
//   0x41464B) read g_sndCpuClass instead: 2 = the game's own Waves Reverb on 3D buffers and the area presets (On, after a
//   probe buffer with the reverb was made at the first frame), 0 = Off. The render read 0x4030B2 stays the game's.
// - Night Mode: loud sounds quieter, quiet ones up a little, at the game's SetVolume calls (sound_sim.h SndNightDb).
// v3.119.0 SND3119 (staging/v3119in/NOTES_A.md; the user, 2026-12-30: "Within the options menu, I do not hear the change
// immediately"): - each slot's volume and pan as the GAME set them are kept (g_sndKept); a change of Night Mode, Voice Volume,
//   Stereo Width or Headphones sets everything that plays anew from them at the next frame end (SndRedoAll), so nothing is
//   changed twice and Off is the game's own again. The streams need none of it: the game hands their volume over at every update.
// - Night Mode goes by the loudness of the sound, not by its set volume alone, and takes in Play3D's first volume (0x40A01F),
//   the only one a short 3D sound ever gets (it began at full level and dropped a frame later, if at all).
// - Room Reverb: a sound that plays on gets its buffer again with / without the effect (sndfollow.inc SdfRevAgain); the row
//   plays one sound of the game's own with the echo, as menus have none; counters for both settings in the minute's lines.
// - v3.73 P1: Voice Volume (Sound > Voice Volume, [Sound] VoiceVolume 0..100, default 100): the in-game voices (the sound.pac
//   entries of voice_entries.h) are lowered by dB' = dB + 2000 log10(pct / 100) at the same two stubs, after Night Mode. The
//   slot is told by its end / loopStart offsets (sound_sim.h SndVoiceMap, built from the pack's table at the first frame): no new
//   patch site. At 100 the volume path returns before it reads anything (bit-identical to v3.72.2).
//   v3.94.0 VOICE: + the streams that hold speech alone (voice_streams.h), at the streams' stub; full cut-scenes and films are one
//   mixed track each and stay as they are.
//   v3.102.0 VOX: + the cutscenes and films, each with its whole track, and Music Volume no longer lowers them (sndscene.inc).
// Sites (all byte-checked, all or nothing per group with rollback, listed in SH4WM_Patches; none is one of Playable Eileen's
// 14 sound sites, which sit at the functions' entries: these are inside the bodies past PE's resume points; no cheat-table
// aob / assert touches them, ct_conflicts.py --span):
//   pan     0x4090BD (9: add ecx,-3Fh; imul ecx,ecx,9Ch -> call; 4 nop), 0x40B617 (6: imul eax,eax,29Ah -> call; nop)
//   volume  0x4090A6 / 0x409285 / 0x40B5E7 (5 each: push eax; push reg; call [reg+3Ch] -> call a stub doing the same)
//   reverb  the address operands of 0x409AD0 (mov edi,[]), 0x409C63 (cmp [],1), 0x41076F (mov eax,[]), 0x4125DA (cmp [],1)
//   mono    0x40AB4A (6: the mode-0 stereo copy loop -> jmp; both channels decoded and averaged), 0x4115E8 (5: the only call
//           of LoadMusic 0x4092F0 -> a wrapper that notes the pack's music data and folds it in Mono)
// Hidden keys: [Sound] Enabled (1; 0 = none of this: the stock Sound row and sound), PanLaw (Smooth / Stock), HeadphonesFloor
// (9; 6 to 12 dB), MonoFold (1).
// v3.56 SD356 (staging/v356_feedback/w8_sound/PLAN.md; the user's v3.55 issues 4 "no sound for a few seconds after Alt+Tab,
// a wireless headset" and 5 "the game keeps the first sound device"):
// - Background (Sound page, [Sound] Background = Mute / Play, default Mute): DirectSound mutes every buffer made without
//   DSBCAPS_GLOBALFOCUS while another window is in front (the game's cooperative window is not the foreground one; Refined
//   keeps the game running behind other windows, so its sounds go on, muted). Play adds GLOBALFOCUS at the four places the
//   game makes a buffer (Play2D 0x4095FE, Play3D 0x409B02, PlayMusic 0x40A14C, the streams' CreateBuffer 0x40A723: one byte
//   each, the flags' second byte 00 -> 80, byte-checked, all or nothing, listed in SH4WM_Patches, rewritten live). Sounds that
//   start after a change follow it; the ones playing keep their focus until they end.
// - Keep-awake (hidden [Sound] KeepAwake=1, KeepAwakeLevel=8 of 32767): one GLOBALFOCUS buffer of Refined's loops a 45 Hz
//   tone at -72 dBFS (far below hearing) under the game's sound from the first frame, also behind other windows, so the
//   sound device never carries a silent stream and a wireless headset does not fall asleep (and take seconds to wake when
//   the game comes back). Checked every 2 s (restored / played again if DirectSound lost or stopped it).
// - Focus: each change of the game's window being in front is logged with what it does to the sound (40 lines a session).
// - Device watch (hidden [Sound] DeviceWatch=1): a thread of its own (COM, MTA, ole32 loaded at run time) registers an
//   IMMNotificationClient and logs the device the game plays on, every change of Windows' default render device (console
//   role: DirectSound's default) and the game's device going away or coming back; while the default is another device, the
//   Sound Mode line reads "New sound device: restart the game to use it." Following the new device at run time
//   ([Sound] FollowDevice) is NOT built: DirectSound binds to its device when it is made, and re-making it means re-making
//   every buffer, 3D listener, reverb object and stream of the game's sound engine while it plays (PLAN.md: what it would
//   take, the risks; the user decides).
// v3.58 SD358 (staging/v358_feedback/w8_sound/PLAN.md; the user's v3.57 QA: "Music volume at zero does not fully silence the
// music" and "when setting to Mute again the app never mutes in the background on my headset"):
// - Volume 0 = silent (hidden [Sound] ZeroSilent=1): the game's 2D / stream attenuation (0x409040 / 0x40B550) never goes below
//   -60 dB, so its own "0" played at -60 dB (-40 dB with Night Mode High). The three volume hooks now see the level the game set
//   and give DirectSound silence (-10000) when it is the game's 0: Music Volume 0, Effects Volume 0, a pause's master 0.
//   Stream 0x2774 (Room 302) fades itself up to 0 dB whatever it was set to: its set level comes from SndVoice::SetVolume
//   (0x40B2E7, a new 6-byte site: call + nop, byte-checked, rolled back, listed in SH4WM_Patches).
// v3.58 SD358-001 (Codex): SH4Refined.muted names each session Refined holds muted (its session identifier, the time); the
//   next start unmutes only a named session that is still muted; a held session the user changes in the Volume Mixer
//   (another event context than Refined's) is left as they set it.
// v3.58 SD358-003 (Codex): each entry of SH4Refined.muted is "pending" (written before the SetMute) or "muted" (rewritten after
//   it worked); only "muted" unmutes at the next start, a pending one is left as it is (logged) and dropped. A failed marker
//   write is written again at the watch thread's next pass.
// - Background Mute by the sound session (hidden [Sound] SessionMute=1): while another window is in front, the device-watch
//   thread mutes every audio session of the game's process (DirectSound, the films' sound, the keep-awake tone) on every
//   active output device, and unmutes only those it muted when the game is in front again. The four buffer sites then carry
//   the global focus in both modes (DirectSound's own focus rule is not needed), so Mute and Play apply at once to sounds
//   already playing. A session muted by the user in Windows' mixer is left alone. The file SH4Refined.muted marks sessions
//   held muted by Refined; when the game ended behind other windows, the next start unmutes them. Without a session to
//   mute, Mute is v3.56's (the game's own focus rule for new sounds) and the keep-awake tone stops behind other windows.
// v3.61 SD361 (staging/v361_feedback/w10_sound/PLAN.md; USER_FEEDBACK_v360 QA 1, LOGCHECK_v360.md 2.1): Background Mute follows
//   the device. An unmute whose device is gone (hr 88890004) stays named and is tried again: in a burst of quick passes after
//   every device change and every move of the game's sound, in front again, at the exit (sndmute_sim.h). In front again,
//   after the held sessions, every session of the game on every active device is looked at: a named one (Refined's own mute,
//   which Windows gave back to the device's new session) is unmuted, and with the hidden [Sound] FrontUnmuteAll=1 (default)
//   any muted session of the game, except one the user muted again in the Volume Mixer while Refined held it. Behind other
//   windows, the new device's session is muted in the burst after the move; the 2 s re-sweep runs by time.
// v3.59 SD359 (staging/v359_feedback/w10_sound/PLAN.md; the user's 22:48 crash "after switching off my headset", LOGCHECK_v358.md
// section 1):
// - The lost-device guard (hidden [Sound] LostDeviceGuard=1): the game never tests IDirectSound8::CreateSoundBuffer; on a lost
//   device it returns DSERR_BUFFERLOST with no buffer and the game reads through NULL (0x40A1E5: PlayMusic restarting the
//   music layers when a pause ended). At the create sites the call + the load behind it (7 bytes, byte-checked: PlayMusic
//   0x40A1DE, the streams' CreateBuffer 0x40A797, and Play2D 0x409691 / Play3D 0x409BC5 unless Playable Eileen's own guard holds
//   them) call a stub that hands the game a silent stand-in buffer (snddummy_sim.h) when no real one comes back. All or nothing,
//   rolled back, listed in SH4WM_Patches. The first stand-in is logged, then a count each minute while it grows and at the close.
// - Following the new default device at run time ([Sound] FollowDevice) is still not built (PLAN.md section 2: what it needs);
//   the device watch's lines say a restart is needed, and that the game runs on silent meanwhile.
// v3.60 SD360 (staging/v360_feedback/w9_sound/PLAN.md; the user's v3.59 QA 1 "whether or not the sound will return to my
// headphones or another Bluetooth device ... Silent Hill 4 is no longer showing up in the Windows 11 volume mixer" and
// improvement 1 "a sound option for audio device"; LOGCHECK_v359.md section 3): sndfollow.inc.
// - Following the device is built (hidden [Sound] FollowDevice=1): when the device the game plays on goes away, or the target
//   (the Audio Device when it is connected, else Windows' default) changes, DirectSound is made again on the target at a safe
//   frame end after a settle time (hidden FollowSettle 2000 ms), all or nothing for the device, every buffer of the game made
//   again (2D, 3D, music, streams, the listener, reverb, the keep-awake tone; stand-ins where one cannot be), so the game's
//   sound comes back and the game is in the volume mixer again. The lost-device guard stays underneath.
// - Sound > Audio Device: Default and every output device by a short name; [Sound] Device ({GUID} or Default) + DeviceName;
//   the start's DirectSoundCreate8 0x40C10C opens it (hidden [Sound] AudioDevice=1). SH4Refined.muted drops entries of a
//   device Windows no longer knows.
#include "sound_sim.h"
#include "snddummy_sim.h"  // v3.59 SD359: the lost-device guard's silent stand-in buffers
static int QlSoundHeld(void);  // v3.52 MERGE: extramenu.inc (QL352): 1 while Quick Load from the pause holds the sound
static void SdvReadIni(void);      // v3.60 SD360: sndfollow.inc (included after the device watch's helpers)
static void SdvSiteInstall(void);  // v3.60 SD360
static void SdvTexts(void);        // v3.60 SD360

#define SND_BYTE (CFG[0x0C])                                  // the live Options block's Sound (0 / 1 / 2)
#define SND_CACHE (*(volatile int *)0x13D6658)               // 0x56C420's last mode (what the engine was told)
#define SND_STATE (*(volatile int *)0x6E8FD8)                // gSndMgr.state (the engine's mode)
#define SND_DEV (*(void *volatile *)0x6E8FDC)                // gSndMgr.ds (IDirectSound8 *)
#define SND_HAVE (*(volatile int *)0x6018D8)                 // gSndEnabled (0 = no sound device)
#define SND_OPTS_READ (*(volatile int *)0x1092224)           // OptionsLoadFromSave 0x524470 has run (set at its end only)
#define SND_PACK ((BYTE *)0xEC5560)                          // SndPack (gSndMgr + 0x7DC588): music[6] +0x10A4, musicData +0x10F0
#define SND_APPLY(m) ((void(__cdecl *)(int))0x56C420)(m)    // the game's Sound apply (the row's and the boot's)
#define SND_VTC(o, i) ((*(void ***)(o))[i])

static int g_sndOn;                    // [Sound] Enabled (hidden, default 1) and the install ran
static volatile LONG g_sndMode = -1;   // SND_MODE_*; -1 = not known before the first frame (the first start)
static int g_sndMigrate;               // 1 = [Sound] Mode missing (or a new ini): from the save's byte at the first frame; 2 = not a mode
static char g_sndModeRaw[64];          // the ini's Mode text when it was not a mode
static volatile LONG g_sndWidth = 100, g_sndReverb = 1, g_sndNight;
static volatile LONG g_sndVoice = 100;  // v3.73 P1: [Sound] VoiceVolume, percent of the voices' own volume
static SndVoiceMap g_sndVmA, g_sndVmB;  // v3.73 P1: the slot -> voice entry map (two copies: the hooks read one while the other is built)
static const SndVoiceMap *volatile g_sndVmap;  // the live one (NULL until the first build)
static int g_sndVmInfo, g_sndVmTick;            // v3.73 P1: the first build is logged; frames since the last table check
static int g_sndLawStock;              // hidden [Sound] PanLaw=Stock
static int g_sndFloor = SND_FLOOR_DEF; // hidden [Sound] HeadphonesFloor, in hundredths of a dB
static int g_sndMonoFold = 1;          // hidden [Sound] MonoFold
static int g_sndPanOn, g_sndVolOn, g_sndRevOn, g_sndMonoOn, g_sndMusicOn;  // the site groups in place
static volatile LONG g_sndRevProbe = -1;    // -1 not probed yet, 0 DirectSound could not make a buffer with the reverb, 1 ok
static volatile DWORD g_sndCpuClass;        // what the four sound reads of [0xED4F40] see (2 = reverb, 0 = none)
static int g_sndPanA[128], g_sndPanB[128], g_sndStrA[31], g_sndStrB[31];
static const int *volatile g_sndPan2D = g_sndPanA, *volatile g_sndPanStr = g_sndStrA;
static int g_sndStarted;               // the first frame's work is done
static int g_sndTickOff;               // the frame-end work faulted: off for this session
static DWORD g_sndMinuteAt;
static LONG g_snapSndMode = -1, g_snapSndWidth, g_snapSndReverb, g_snapSndNight, g_snapSndVoice;  // v3.73 P1: + Voice Volume
static int g_sndRowOn, g_sndMenu, g_sndPageBuilt;
static DWORD g_rowsSnd[7 * 7 + 1];     // the Sound page: Stereo Width, Room Reverb, Night Mode, Background, Audio Device, Voice Volume, Back  // v3.56 SD356: + Background  // v3.60 SD360: + Audio Device  // v3.73 P1: + Voice Volume
static DWORD g_rowsSnd1[8 * 7];        // Option 1's own copy when the Menu Font row did not make one (7 rows + the end mark)
static DWORD g_sndModeIds[SND_MODE_N], g_sndWidthIds[11], g_sndRevIds[SND_REV_N], g_sndNightIds[SND_NIGHT_N], g_sndVoiceIds[100 / SND_VOICE_STEP + 1];
// counters (the hooks may run on any thread the game's sound code runs on: interlocked)
enum { SNC_V2D, SNC_V3D, SNC_VSTR, SNC_NIGHT, SNC_P2D, SNC_P2D_ONE, SNC_P2D_STOCKONE, SNC_PSTR, SNC_PSTR_ONE,
       SNC_PSTR_STOCKONE, SNC_MUSICFOLD, SNC_Z2D, SNC_Z3D, SNC_ZSTR, SNC_VOICE, SNC_N };  // v3.58 SD358: + the volumes made silent  // v3.73 P1: + the voice volumes lowered
static volatile LONG g_sndC[SNC_N];
// v3.119.0 SND3119: each slot's volume and pan as the game set them (the hooks write, the frame end reads: the game thread)
typedef struct { void *buf; int raw, db, pan; BYTE site, on, hasPan; } SndKept;
static SndKept g_sndKept[SND_PACK_SLOTS];
static unsigned g_sndPanSlot = SND_PACK_SLOTS;  // SetVolumePan: the pan site comes right after its volume site, on one thread
static volatile LONG g_sndRedo;                 // 1 = the volumes and pans of what plays are set anew at the next frame end
static volatile LONG g_sndRevRedo;              // frames until the playing sounds follow Room Reverb (the game picks the area first)
static volatile LONG g_sndRevSample;            // the row asked to hear it
#define SND_REV_SAMPLE 0x9C9A                   // the game's own "item put into the chest": short, dry, always in memory (sound.pac)
static const char *volatile g_sndRedoWhy = "";
static short g_sndClip[SND_PACK_ENTRIES];       // the clips' own loudness (0 = not measured yet)
static int g_sndClipMus;                        // the open seq*.pac's
static const BYTE *g_sndClipMusOf;              // the seq*.pac block g_sndClipMus is of, and its table's fingerprint
static unsigned g_sndClipMusFp;
static volatile LONG g_sndNightDn[3], g_sndNightUp[3];      // the minute: how many, the sum and the most (hundredths of a dB)
static volatile LONG g_sndRevC[2][SND_RS_N], g_sndRevEnv[12];  // the minute: starts by kind (2D, 3D) and how; the presets
static volatile LONG g_sndRevFirst;             // 1 + 100 x preset + 10 x 3D: the first sound with the echo since it was switched on
static volatile LONG g_sndMonoBlocks;  // stereo stream blocks folded (the 0x40AB4A stub)
// the unfolded copy of the seq*.pac music (made at the first fold of a load)
static BYTE *g_sndMusicData, *g_sndMusicCopy;
static SIZE_T g_sndMusicSize;
static int g_sndMusicFolded;
// v3.56 SD356: Background, keep-awake, focus, the device watch
static int InFront(void);                   // sh4windowmod.c (the window code, after this file): the game's window is in front
static volatile LONG g_sndBg;               // [Sound] Background: SND_BG_MUTE / SND_BG_PLAY
static int g_sndBgOn;                       // the four buffer sites are in (the row is inert without them)
static LONG g_snapSndBg;
static int g_sndKeepOn = 1, g_sndKeepLevel = SND_KA_LEVEL_DEF;  // hidden [Sound] KeepAwake, KeepAwakeLevel (0 .. 64)
static void *g_sndKeepBuf;                  // the keep-awake buffer (IDirectSoundBuffer *; the game thread only)
static DWORD g_sndKeepAt;                   // its last status check
static short g_sndKeepPcm[SND_KA_SAMPLES];
static int g_sndDevWatch = 1;               // hidden [Sound] DeviceWatch
static volatile LONG g_sndDevNote;          // 1 = the default device is not the game's, or the game's is gone (Sound Mode's line)
static LONG g_sndDevNoteShown;
static int g_sndFront = -1;                 // the game's window was in front at the last look (-1 = not looked yet)
static DWORD g_sndFrontAt, g_sndFocusAt;
// v3.58 SD358: Volume 0 = silent; Background Mute by the sound session
static int g_sndZeroOn = 1;                 // hidden [Sound] ZeroSilent
static int g_sndZero2DOk, g_sndZeroStrOk;   // the code around the 2D / stream hooks is the GOG v7 code (the set level readable)
static int g_sndStrSetOn;                   // the 0x40B2E7 site is in
static volatile LONG g_sndStrSet[4] = { SND_STR_UNSET, SND_STR_UNSET, SND_STR_UNSET, SND_STR_UNSET };  // each channel's set level
static int g_sndSessOn = 1;                 // hidden [Sound] SessionMute
static int g_sndGuardOn = 1;                // v3.59 SD359: hidden [Sound] LostDeviceGuard
static volatile LONG g_sndSessOk;           // the watch thread can mute the game's sessions (it found one, SetMute worked)
static volatile LONG g_sndMuteReq = -1;     // to the watch thread: 1 mute, 0 unmute, -1 nothing
static volatile LONG g_sdAlive;             // the watch thread runs its loop
static HANDLE g_sdDone;                     // set by the watch thread after each mute / unmute request
static int g_sndMuteWant;                   // the last request sent (the game thread)
static int g_sndKeepHeld;                   // the keep-awake tone is stopped (Mute without a session, behind other windows)
static int g_sndStaleShown;                 // the fallback's "made with the global focus" count was logged for this time behind
static int g_sndBgSyncOff;                  // the buffer sites could not follow the session's state: they keep the mode's byte
static DWORD g_sndExitAt;                   // WM_CLOSE: no new mute for 3 s (the game is closing)
// v3.60 SD360: the device watch's callbacks and the follow (sndfollow.inc)
static volatile LONG g_sdvDirty;            // a device came, went or changed state: the watch thread lists them again
static volatile LONG g_sdfEvt;              // a device event for the follow (the game thread takes it)
static volatile LONG g_sdfMoved;            // the game thread made DirectSound on another device (the watch thread resets its notes)
static volatile LONG g_sdfDead;             // the device DirectSound plays on went away (or its buffers are lost) since it was made
static volatile LONG g_sdfNoteAt;           // v3.61 SD361: the tick of the first device notification the follow has not taken yet (0 = none)
static volatile LONG g_sdRetryN;            // v3.61 SD361: the game's sessions Refined muted and could not unmute yet (the watch thread sets it)
static int g_sdFrontAll = 1;                // v3.61 SD361: hidden [Sound] FrontUnmuteAll: in front again, every muted session of the game is unmuted
static int g_sdCsOk;                        // g_sdCs is initialised (SdStart)

// ---------------------------------------------------------------- texts (MSG_V52 + 0 .. 23: SND352's ids)
enum { SNDM_T, SNDM_L_WIDTH, SNDM_L_REV, SNDM_L_NIGHT, SNDM_L_BACK, SNDM_D_MODE, SNDM_D_WIDTH, SNDM_D_REV, SNDM_D_NIGHT,
       SNDM_D_BACK, SNDM_V_MODE0, SNDM_V_OFF = SNDM_V_MODE0 + SND_MODE_N, SNDM_V_ON, SNDM_V_LOW, SNDM_V_HIGH, SNDM_V_WIDTH,
       SNDM_L_VOICE, SNDM_D_VOICE, SNDM_V_VOICE, SNDM_V_STRONG, SNDM_N };  // 23 of 24 (V52 + 19 .. 21: the Voice Volume row's label, description, value; 22 Room Reverb's Strong (v3.119.0); 23 still free)  // v3.73 P1
typedef char SndTextsFit[SNDM_N <= 24 ? 1 : -1];
static BYTE g_txtSnd[SNDM_N][192];
static const BYTE *SndText(int id)
{
    const int i = id - MSG_V52;
    return g_txtSnd[i >= 0 && i < SNDM_N ? i : SNDM_D_BACK];
}
// v3.56 SD356: the Background row's texts (MSG_V56 + 112 .. 127: SD356's ids)
enum { SDM_L_BG, SDM_D_BG, SDM_V_MUTE, SDM_V_PLAY, SDM_N };
#define SDM_BASE (MSG_V56 + 112)
typedef char SdTextsFit[SDM_N <= 16 ? 1 : -1];
static BYTE g_txtSd[SDM_N][192];
static DWORD g_sndBgIds[SND_BG_N];
static const BYTE *SdText(int id)
{
    const int i = id - SDM_BASE;
    return g_txtSd[i >= 0 && i < SDM_N ? i : SDM_D_BG];
}
static void SndTextsDynamic(void)  // the texts that follow the settings (one id each: the row shows the current one)
{   // v3.53 OL1: the plan's words, one line a value (PLAN section 5, Sound); the Enter part while the row opens the page
    static const char *const kModeD[SND_MODE_N] = { OLW_SOUND_SOUND_MODE_VD_MONO, OLW_SOUND_SOUND_MODE_VD_STEREO,
                                                    OLW_SOUND_SOUND_MODE_VD_HEADPHONES, OLW_SOUND_SOUND_MODE_VD_SURROUND };
    static const char *const kNightD[SND_NIGHT_N] = { OLW_SOUND_NIGHT_MODE_VD_OFF, OLW_SOUND_NIGHT_MODE_VD_LOW,
                                                      OLW_SOUND_NIGHT_MODE_VD_HIGH };
    char t[192];
    const int m = (unsigned)g_sndMode < SND_MODE_N ? (int)g_sndMode : SND_MODE_STEREO;
    const char *d = kModeD[m];
    if (!g_sndPanOn && (m == SND_MODE_STEREO || m == SND_MODE_HEADPHONES)) d = g_sndLawStock ? OLW_SND_PAN_STOCK : OLW_SND_PAN_NA;
    if (g_sndDevNote) d = OLW_SND_DEVICE_NEW;  // v3.56 SD356: the default device is another one (or the game's is gone)
    sprintf_s(t, sizeof t, "%s%s", d, g_sndMenu ? OLW_SND_ENTER : "");
    Encode(g_txtSnd[SNDM_D_MODE], sizeof g_txtSnd[0], t);
    sprintf_s(t, sizeof t, "%d %%", (int)g_sndWidth);
    Encode(g_txtSnd[SNDM_V_WIDTH], sizeof g_txtSnd[0], t);
    if (!g_sndPanOn) d = g_sndLawStock ? OLW_SND_WIDTH_STOCK : OLW_NA_SESSION;
    else d = g_sndWidth >= 100 ? OLW_SOUND_STEREO_WIDTH_VD_100 : OLW_SOUND_STEREO_WIDTH_D;  // (Mono: OL2's grey line)
    Encode(g_txtSnd[SNDM_D_WIDTH], sizeof g_txtSnd[0], d);
    if (!g_sndRevOn) d = OLW_NA_SESSION;
    else if (g_sndRevProbe == 0) d = OLW_SND_REV_NOPROBE;
    else d = g_sndReverb > 1 ? OLW_SOUND_ROOM_REVERB_VD_STRONG : g_sndReverb ? OLW_SOUND_ROOM_REVERB_VD_ON : OLW_SOUND_ROOM_REVERB_VD_OFF;
    Encode(g_txtSnd[SNDM_D_REV], sizeof g_txtSnd[0], d);
    Encode(g_txtSnd[SNDM_D_NIGHT], sizeof g_txtSnd[0], !g_sndVolOn ? OLW_NA_SESSION : kNightD[(unsigned)g_sndNight < SND_NIGHT_N ? (int)g_sndNight : 0]);
    sprintf_s(t, sizeof t, "%d %%", (int)g_sndVoice);  // v3.73 P1: Voice Volume (one text: the current value, as Stereo Width)
    Encode(g_txtSnd[SNDM_V_VOICE], sizeof g_txtSnd[0], t);
    Encode(g_txtSnd[SNDM_D_VOICE], sizeof g_txtSnd[0], !g_sndVolOn ? OLW_NA_SESSION : g_sndVoice >= 100 ? OLW_SOUND_VOICE_VOLUME_VD_100 : OLW_SOUND_VOICE_VOLUME_D);
    Encode(g_txtSd[SDM_D_BG], sizeof g_txtSd[0], !g_sndBgOn ? OLW_NA_SESSION : g_sndBg ? OLW_SOUND_BACKGROUND_VD_PLAY
                                                                                       : OLW_SOUND_BACKGROUND_VD_MUTE);  // v3.56 SD356
}
static void SndTexts(void)
{
    int k;
    static const char *const kModeV[SND_MODE_N] = { OLW_SOUND_SOUND_MODE_V_MONO, OLW_SOUND_SOUND_MODE_V_STEREO,
                                                    OLW_SOUND_SOUND_MODE_V_HEADPHONES, OLW_SOUND_SOUND_MODE_V_SURROUND };  // v3.53 OL1: Surround (was "Surround (3D)")
    Encode(g_txtSnd[SNDM_T], sizeof g_txtSnd[0], OLW_T_SOUND);  // v3.53 OL1
    Encode(g_txtSnd[SNDM_L_WIDTH], sizeof g_txtSnd[0], OLW_SOUND_STEREO_WIDTH_L);
    Encode(g_txtSnd[SNDM_L_REV], sizeof g_txtSnd[0], OLW_SOUND_ROOM_REVERB_L);
    Encode(g_txtSnd[SNDM_L_NIGHT], sizeof g_txtSnd[0], OLW_SOUND_NIGHT_MODE_L);
    Encode(g_txtSnd[SNDM_L_VOICE], sizeof g_txtSnd[0], OLW_SOUND_VOICE_VOLUME_L);  // v3.73 P1
    Encode(g_txtSnd[SNDM_L_BACK], sizeof g_txtSnd[0], OLW_BACK);
    Encode(g_txtSnd[SNDM_D_BACK], sizeof g_txtSnd[0], OLW_BACK_DISPLAY);  // v3.53 OL1: was "Back to Option 1."
    for (k = 0; k < SND_MODE_N; ++k) {
        Encode(g_txtSnd[SNDM_V_MODE0 + k], sizeof g_txtSnd[0], kModeV[k]);
        g_sndModeIds[k] = MSG_V52 + SNDM_V_MODE0 + k;
    }
    Encode(g_txtSnd[SNDM_V_OFF], sizeof g_txtSnd[0], OLW_SOUND_ROOM_REVERB_V_OFF);  // v3.53 OL1
    Encode(g_txtSnd[SNDM_V_ON], sizeof g_txtSnd[0], OLW_SOUND_ROOM_REVERB_V_ON);
    Encode(g_txtSnd[SNDM_V_STRONG], sizeof g_txtSnd[0], OLW_SOUND_ROOM_REVERB_V_STRONG);
    Encode(g_txtSnd[SNDM_V_LOW], sizeof g_txtSnd[0], OLW_SOUND_NIGHT_MODE_V_LOW);
    Encode(g_txtSnd[SNDM_V_HIGH], sizeof g_txtSnd[0], OLW_SOUND_NIGHT_MODE_V_HIGH);
    for (k = 0; k < 11; ++k) g_sndWidthIds[k] = MSG_V52 + SNDM_V_WIDTH;  // one text: the current width (SndTextsDynamic)
    g_sndRevIds[0] = MSG_V52 + SNDM_V_OFF, g_sndRevIds[1] = MSG_V52 + SNDM_V_ON, g_sndRevIds[2] = MSG_V52 + SNDM_V_STRONG;
    g_sndNightIds[0] = MSG_V52 + SNDM_V_OFF, g_sndNightIds[1] = MSG_V52 + SNDM_V_LOW, g_sndNightIds[2] = MSG_V52 + SNDM_V_HIGH;
    for (k = 0; k <= 100 / SND_VOICE_STEP; ++k) g_sndVoiceIds[k] = MSG_V52 + SNDM_V_VOICE;  // v3.73 P1: one text: the current volume (SndTextsDynamic)
    Encode(g_txtSd[SDM_L_BG], sizeof g_txtSd[0], OLW_SOUND_BACKGROUND_L);  // v3.56 SD356
    Encode(g_txtSd[SDM_V_MUTE], sizeof g_txtSd[0], OLW_SOUND_BACKGROUND_V_MUTE);
    Encode(g_txtSd[SDM_V_PLAY], sizeof g_txtSd[0], OLW_SOUND_BACKGROUND_V_PLAY);
    g_sndBgIds[SND_BG_MUTE] = SDM_BASE + SDM_V_MUTE, g_sndBgIds[SND_BG_PLAY] = SDM_BASE + SDM_V_PLAY;
    SdvTexts();  // v3.60 SD360: Audio Device (its values follow the device list)
    SndTextsDynamic();
}

// ---------------------------------------------------------------- the pan tables
static int SndModeNow(void) { return (unsigned)g_sndMode < SND_MODE_N ? (int)g_sndMode : SND_MODE_STEREO; }
static void SndRedoAsk(const char *what);  // v3.119.0 SND3119
static void SndRebuild(void)  // the hooks read one pair while the other is built, then the pointers swap
{
    const int hp = SndModeNow() == SND_MODE_HEADPHONES;
    int *t = g_sndPan2D == g_sndPanA ? g_sndPanB : g_sndPanA, *s = g_sndPanStr == g_sndStrA ? g_sndStrB : g_sndStrA;
    SndBuildPans(t, s, (int)g_sndWidth, hp ? g_sndFloor : 0);
    InterlockedExchangePointer((PVOID volatile *)&g_sndPanStr, s);
    InterlockedExchangePointer((PVOID volatile *)&g_sndPan2D, t);
    if (g_sndStarted) SndRedoAsk("Sound Mode or Stereo Width");  // v3.119.0 SND3119
}

// ---------------------------------------------------------------- hooks (integer work only: the sites hold x87 state)
static int __cdecl SndPan2DC(int p)  // 0x4090BD: the game's pan 0..127 -> DirectSound's
{
    int v, s;
    if ((unsigned)p > 127) return SndPanStock2D(p);  // never seen; the game's own formula
    v = g_sndPan2D[p];
    s = SndPanStock2D(p);
    InterlockedIncrement(&g_sndC[SNC_P2D]);
    if (SndAbs(v) >= SND_ONE_EAR) InterlockedIncrement(&g_sndC[SNC_P2D_ONE]);
    if (SndAbs(s) >= SND_ONE_EAR) InterlockedIncrement(&g_sndC[SNC_P2D_STOCKONE]);
    if (g_sndPanSlot < SND_PACK_SLOTS) g_sndKept[g_sndPanSlot].pan = p, g_sndKept[g_sndPanSlot].hasPan = 1;  // v3.119.0 SND3119
    return v;
}
static int __cdecl SndPanStrC(int p)  // 0x40B617: a stream's pan -15..15 (the caller checked the range)
{
    int v;
    if (p < -15 || p > 15) return SndPanStockStream(p);
    v = g_sndPanStr[p + 15];
    InterlockedIncrement(&g_sndC[SNC_PSTR]);
    if (SndAbs(v) >= SND_ONE_EAR) InterlockedIncrement(&g_sndC[SNC_PSTR_ONE]);
    if (SndAbs(SndPanStockStream(p)) >= SND_ONE_EAR) InterlockedIncrement(&g_sndC[SNC_PSTR_STOCKONE]);
    return v;
}
// v3.119.0 SND3119: the loudness of what a slot plays (sound_sim.h SndClipDb), measured once per clip from the pack in memory, the
// first time Night Mode asks (its start has just copied the clip from there). *music = 1: it plays from the seq*.pac.
static int SndClipMeasure(const BYTE *base, const SndPackEnt *e)
{
    MEMORY_BASIC_INFORMATION m;
    int v = 0;
    if (base && VirtualQuery(base, &m, sizeof m) && m.State == MEM_COMMIT && e->offset < m.RegionSize && e->size <= m.RegionSize - e->offset)
        v = SndClipDb(base + e->offset, e->size);
    return v ? v : SND_CLIP_DEF;
}
static int SndSlotEntry(unsigned slot, const SndPackEnt *tab, int n)  // the pack entry with the slot's end and loop start, -1 = none
{
    const BYTE *const s = SND_PACK + 0x10F8 + slot * 0x40;
    const unsigned end = *(const unsigned *)(s + 0x30), ls = *(const unsigned *)(s + 0x2C);
    int i;
    for (i = 0; i < n; ++i)
        if (tab[i].size && tab[i].offset + tab[i].size == end && tab[i].offset + tab[i].loop == ls) return i;
    return -1;
}
#define SND_ENTRIES ((const SndPackEnt *)SND_PACK)
#define SND_MUSIC ((const SndPackEnt *)(SND_PACK + 0x10A4))
static int SndClipOfSlot(unsigned slot)
{
    int i;
    if (slot >= SND_PACK_SLOTS) return SND_CLIP_DEF;
    __try {
        if ((i = SndSlotEntry(slot, SND_MUSIC, 6)) >= 0) {
            const BYTE *const md = *(BYTE *const volatile *)(SND_PACK + 0x10F0);
            const unsigned fp = SndPackFinger(SND_MUSIC, 6);
            if (md != g_sndClipMusOf || fp != g_sndClipMusFp) g_sndClipMus = 0, g_sndClipMusOf = md, g_sndClipMusFp = fp;
            if (!g_sndClipMus) {  // the loudest layer stands for all: the layers keep their balance
                int k, best = SND_VOL_MIN;
                for (k = 0; k < 6; ++k)
                    if (SND_MUSIC[k].size && (i = SndClipMeasure(md, &SND_MUSIC[k])) != SND_CLIP_DEF && i > best) best = i;
                g_sndClipMus = best > SND_VOL_MIN ? best - SND_CLIP_MUSIC : SND_CLIP_STREAM;
            }
            return g_sndClipMus;
        }
        if ((i = SndSlotEntry(slot, SND_ENTRIES, SND_PACK_ENTRIES)) >= 0) {
            if (!g_sndClip[i]) g_sndClip[i] = (short)SndClipMeasure(*(BYTE *const volatile *)(SND_PACK + 0x10EC), &SND_ENTRIES[i]);
            return g_sndClip[i];
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return SND_CLIP_DEF;
}
static void SndNightCount(volatile LONG *c, int d)
{
    InterlockedIncrement(&c[0]);
    InterlockedExchangeAdd(&c[1], d);
    if (d > c[2]) InterlockedExchange(&c[2], d);
}
static int SndNightAdj(int db, int clip, int kind)  // Off: the volume as it came
{
    const int n = (int)g_sndNight;
    int o;
    if (n <= 0) return db;
    o = SndNightDb(db, clip, kind, n);
    if (o != db) {
        InterlockedIncrement(&g_sndC[SNC_NIGHT]);
        SndNightCount(o < db ? g_sndNightDn : g_sndNightUp, SndAbs(o - db));
    }
    return o;
}
static int SndVolAdj(int db, unsigned slot, int kind) { return g_sndNight <= 0 ? db : SndNightAdj(db, SndClipOfSlot(slot), kind); }
// v3.73 P1: Voice Volume, after Night Mode. slot = the SndPack slot (SetVolumePan / SetVolume3D's first argument, 0 .. 59); the sound
// it plays is told by its end (+0x30) and loopStart (+0x2C) offsets (sound_sim.h SndVoiceMap); the open seq*.pac table (SndPack
// +0x10A4, 6 entries) tells a music slot. Unknown, out of range or not a voice: the volume as it came. At 100 % nothing is read.
static int g_sndVoiceTrace;       // v3.74.0 VT374: hidden [Sound] VoiceTrace=1 (the first 300 volume calls below 100 %, integers only: the hooks hold x87 state)
static volatile LONG g_sndVoiceTraceN;
static const char *const kSndVsiteName[SND_VSITE_N] = { "2D 004090A6", "3D set 00409285", "Play3D first 0040A01F" };  // v3.74 VO374
static int SndVoiceAdj(int db, unsigned slot, int site)
{
    const SndVoiceMap *m;
    int o;
    unsigned tEnd = 0, tLs = 0;
    if (g_sndVoice >= 100) return db;  // the safety property: v3.72.2's path, bit for bit
    m = g_sndVmap;
    if (!m || m->n <= 0 || slot >= SND_PACK_SLOTS) return db;
    __try {
        const BYTE *const s = SND_PACK + 0x10F8 + slot * 0x40;
        tEnd = *(const unsigned *)(s + 0x30), tLs = *(const unsigned *)(s + 0x2C);
        o = SndVoiceApply(m, db, (int)g_sndVoice, *(const unsigned *)(s + 0x30), *(const unsigned *)(s + 0x2C),
                          (const SndPackEnt *)(SND_PACK + 0x10A4), 6);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return db;
    }
    if (o != db) InterlockedIncrement(&g_sndC[SNC_VOICE]);
    if (g_sndVoiceTrace) {  // v3.74.0 VT374: each clip (end, loopStart) ONCE PER SITE, up to 300 lines (the first run's 300 calls were all ambience)
        static unsigned seen[300][3];  // v3.74 VO374: + the site
        LONG i, n = g_sndVoiceTraceN;
        if (n > 300) n = 300;
        for (i = 0; i < n; ++i) if (seen[i][0] == tEnd && seen[i][1] == tLs && seen[i][2] == (unsigned)site) break;
        if (i == n && n < 300 && (i = InterlockedIncrement(&g_sndVoiceTraceN)) <= 300) {
            seen[i - 1][0] = tEnd, seen[i - 1][1] = tLs, seen[i - 1][2] = (unsigned)site;
                Log("sound: voice trace: clip %ld: slot %u end %08X loopStart %08X -> entry %d; dB %d -> %d; site %s; caller %08lX", (long)i, slot, tEnd, tLs,
            SndVoiceLookup(m, tEnd, tLs, (const SndPackEnt *)(SND_PACK + 0x10A4), 6), db, o,
            (unsigned)site < SND_VSITE_N ? kSndVsiteName[site] : "?", (unsigned long)(ULONG_PTR)_ReturnAddress());
        }
    }
    return o;
}
// v3.119.0 SND3119: what DirectSound gets for a volume the game set at one of the three sites: the hooks and SndRedoAll both come
// here with the game's own value (raw = SetVolumePan's level before its attenuation, the 2D site only)
static int SndVolOut(int site, int raw, int db, unsigned slot)
{
    if (g_sndZeroOn && site == SND_VSITE_2D && g_sndZero2DOk && SndZero2D(raw, db) != db) {  // the game's 0: silence (not its -60 dB floor)
        InterlockedIncrement(&g_sndC[SNC_Z2D]);
        return SND_VOL_MIN;
    }
    if (g_sndZeroOn && site == SND_VSITE_3D && SndZero3D(db) != db) {  // v3.58 SD358 (Play3D's first volume: -96 dB as it is)
        InterlockedIncrement(&g_sndC[SNC_Z3D]);
        return SND_VOL_MIN;
    }
    return SndVoiceAdj(SndVolAdj(db, slot, site == SND_VSITE_2D ? SND_NP_2D : SND_NP_3D), slot, site);
}
static void SndKeep(int site, int raw, int db, unsigned slot)
{
    SndKept *k;
    if (slot >= SND_PACK_SLOTS) return;
    k = &g_sndKept[slot];
    k->buf = *(void *volatile *)(SND_PACK + 0x10F8 + slot * 0x40 + 4);
    k->raw = raw, k->db = db, k->site = (BYTE)site, k->hasPan = 0, k->on = 1;
}
static void SndKeptMoved(int slot, const void *old, void *nb)  // sndfollow.inc made the slot's buffer again
{
    if (g_sndKept[slot].on && g_sndKept[slot].buf == old) g_sndKept[slot].buf = nb;
}
static void SndStartCount(unsigned slot, int is3d)  // Room Reverb: did this sound get the effect (Play2D / Play3D made it before)
{
    const int env = *(volatile int *)(SND_PACK + 0x2008), e = env >= 0 && env < 12 ? env : 0;
    int k;
    if (slot >= SND_PACK_SLOTS) return;
    k = SndRevStart(*(void *volatile *)(SND_PACK + 0x10F8 + slot * 0x40 + 0x3C) != NULL, g_sndCpuClass, !is3d && SndSlotEntry(slot, SND_MUSIC, 6) >= 0, is3d);
    InterlockedIncrement(&g_sndRevC[is3d][k]);
    if (k != SND_RS_GOT) return;
    InterlockedIncrement(&g_sndRevEnv[e]);
    InterlockedCompareExchange(&g_sndRevFirst, 1 + 100 * e + 10 * is3d, 0);
}
// v3.58 SD358: raw = the level SetVolumePan was given ([esp+10h] at 0x4090A6), db = after the game's attenuation
// v3.73 P1: slot = SetVolumePan's slot argument ([esp+0Ch] at the site)
static int __cdecl SndVol2DC(int db, int raw, unsigned slot)
{
    InterlockedIncrement(&g_sndC[SNC_V2D]);
    if (slot < SND_PACK_SLOTS && !*(SND_PACK + 0x10F8 + slot * 0x40)) SndStartCount(slot, 0);  // not active yet: Play2D / PlayMusic
    g_sndPanSlot = slot;
    SndKeep(SND_VSITE_2D, raw, db, slot);
    return SndVolOut(SND_VSITE_2D, raw, db, slot);
}
static int __cdecl SndVol3DC(int db, unsigned slot)  // v3.73 P1: slot = SetVolume3D's slot argument ([esp+0Ch] at 0x409285)
{
    InterlockedIncrement(&g_sndC[SNC_V3D]);
    SndKeep(SND_VSITE_3D, 0, db, slot);
    return SndVolOut(SND_VSITE_3D, 0, db, slot);
}
// v3.74 VO374: Play3D's first volume (0x40A01F; sound_sim.h SndSlotOfBase): base = ebp (the slot's base), pack = ebx (the SndPack).
// v3.119.0 SND3119: Night Mode too (it was left out: a short 3D sound never gets another volume, so it stayed as loud as ever). Off
// and at Voice Volume 100 % the volume goes back unread (v3.72.2's level, bit for bit).
static unsigned g_sndVolP3DOn;
static int __cdecl SndVolP3DC(int db, unsigned base, unsigned pack)
{
    const unsigned slot = SndSlotOfBase(base, pack);
    SndStartCount(slot, 1);
    SndKeep(SND_VSITE_PLAY3D, 0, db, slot);
    return SndVolOut(SND_VSITE_PLAY3D, 0, db, slot);
}
// v3.94.0 VOICE: Voice Volume for the streams that hold speech alone (voice_streams.h), after Night Mode. ch = the channel as below;
// its id at +0x12C028 is the one ApplyVolume itself compares with 0x2774 (g_sndVoiceStrOk: those bytes were checked). At 100 %
// nothing is read. Hidden [Sound] VoiceTrace=1: one line per stream, up to 100.
static int g_sndVoiceStrOk;
static int g_sndSceneOn;  // v3.102.0 VOX: the game's side of the cutscenes is in (sndscene.inc)
static int SndVoiceStrAdj(int db, const BYTE *ch)
{
    int o, id;
    if (g_sndVoice >= 100 || !g_sndVoiceStrOk) return db;
    id = *(const int *)(ch + 0x12C028);
    o = SndStreamRule(db, (int)g_sndVoice, id, g_sndSceneOn);  // v3.102.0 VOX: + the cutscenes' tracks
    if (o != db) InterlockedIncrement(&g_sndC[SNC_VOICE]);
    if (g_sndVoiceTrace) {
        static int seen[100], n;
        int i;
        for (i = 0; i < n; ++i) if (seen[i] == id) break;
        if (i == n && n < 100) {
            seen[n++] = id;
            Log("sound: voice trace: stream %d (%s): dB %d -> %d", id, g_sndSceneOn && SndIsSceneStream(id) ? "cutscene" : SndIsVoiceStream(id) ? "speech" : "left alone", db, o);  // v3.102.0 VOX
        }
    }
    return o;
}
// v3.58 SD358: ch = the channel (SndVoice + r * 0x1AC0C8: +0x12C010 its level, after the 0x2774 fade), self = the SndVoice
static int __cdecl SndVolStrC(int db, const BYTE *ch, const BYTE *self)
{
    InterlockedIncrement(&g_sndC[SNC_VSTR]);
    if (g_sndZeroOn && g_sndZeroStrOk) {
        const ULONG_PTR d = (ULONG_PTR)(ch - self);
        const unsigned r = d % 0x1AC0C8 == 0 && d / 0x1AC0C8 < 4 ? (unsigned)(d / 0x1AC0C8) : 4;
        const int set = g_sndStrSetOn && r < 4 ? (int)g_sndStrSet[r] : SND_STR_UNSET;
        if (SndZeroStream(set, *(const int *)(ch + 0x12C010), db) != db) {
            InterlockedIncrement(&g_sndC[SNC_ZSTR]);
            return SND_VOL_MIN;
        }
    }
    if (!g_sndVoiceStrOk || !SndIsVoiceStream(*(const int *)(ch + 0x12C028)))  // v3.119.0 SND3119: speech alone stays as clear as it is
        db = SndNightAdj(db, SND_CLIP_STREAM, SND_NP_2D);
    return SndVoiceStrAdj(db, ch);  // v3.94.0 VOICE
}

static __declspec(naked) void hkSndPan2D(void)  // 4090BD (call): ecx = the pan 0..127 in, DirectSound's pan out; eax kept
{
    __asm {
        push eax
        push edx
        push ecx
        call SndPan2DC
        add esp, 4
        mov ecx, eax
        pop edx
        pop eax
        ret
    }
}
static __declspec(naked) void hkSndPanStr(void)  // 40B617 (call): eax = panL in, DirectSound's pan out; ecx / edx kept
{
    __asm {
        push ecx
        push edx
        push eax
        call SndPanStrC
        add esp, 4
        pop edx
        pop ecx
        ret
    }
}
static __declspec(naked) void hkSndVol2D(void)  // 4090A6 (call): was push eax; push ecx; call [edx+3Ch] (SetVolume)
{   // v3.58 SD358: + the level SetVolumePan was given: [esp+10h] at the site, [esp+1Ch] here (the return address, ecx, edx)
    // v3.73 P1: + its slot: [esp+0Ch] at the site, [esp+18h] here (then [esp+20h] for the level, after the slot's push)
    __asm {
        push ecx
        push edx
        push dword ptr [esp + 18h]
        push dword ptr [esp + 20h]
        push eax
        call SndVol2DC
        add esp, 0Ch
        pop edx
        pop ecx
        push eax
        push ecx
        call dword ptr [edx + 3Ch]
        ret
    }
}
static __declspec(naked) void hkSndVol3D(void)  // 409285 (call): was push eax; push esi; call [edi+3Ch]
{   // v3.73 P1: + the slot (SetVolume3D's first argument): [esp+0Ch] at the site, [esp+18h] here (after the return address, ecx, edx)
    __asm {
        push ecx
        push edx
        push dword ptr [esp + 18h]
        push eax
        call SndVol3DC
        add esp, 8
        pop edx
        pop ecx
        push eax
        push esi
        call dword ptr [edi + 3Ch]
        ret
    }
}
static __declspec(naked) void hkSndVolP3D(void)  // v3.74 VO374: 40A01F (call): was push eax; push esi; call [edi+3Ch] (Play3D's inlined SetVolume3D)
{
    __asm {
        push ecx
        push edx
        push ebx
        push ebp
        push eax
        call SndVolP3DC
        add esp, 0Ch
        pop edx
        pop ecx
        push eax
        push esi
        call dword ptr [edi + 3Ch]
        ret
    }
}
static __declspec(naked) void hkSndVolStr(void)  // 40B5E7 (call): was push eax; push ecx; call [edx+3Ch]
{   // v3.58 SD358: + esi (the channel) and edi (the SndVoice), as ApplyVolume holds them
    __asm {
        push ecx
        push edx
        push edi
        push esi
        push eax
        call SndVolStrC
        add esp, 0Ch
        pop edx
        pop ecx
        push eax
        push ecx
        call dword ptr [edx + 3Ch]
        ret
    }
}
// v3.58 SD358: 40B2E7 (call + nop): was mov [eax+12C010h], ecx (SndVoice::SetVolume(r, vol): eax = the channel, ecx = vol);
// the store, then the level kept for channel r ([esp+4] at the site = r; [esp+0Ch] here after the return address and edx)
static __declspec(naked) void hkSndStrSet(void)
{
    __asm {
        mov dword ptr [eax + 12C010h], ecx
        push edx
        mov edx, dword ptr [esp + 0Ch]
        cmp edx, 4
        jae done
        mov dword ptr g_sndStrSet[edx * 4], ecx
    done:
        pop edx
        ret
    }
}
// 0x40AB4A (jmp, inside SndVoice::Decode 0x40A960's frame): Monaural with a stereo stream. The stock loop copied the left
// block [esp+1Ch] (16 samples) to the mono buffer [esp+68h]; here the right block is decoded too, exactly as the stereo
// path at 0x40AB6D does (DecodeBlock 0x40A880 is stateless: each 13-byte block carries its own history), into [esp+3Ch],
// and the average is written. Then the common tail 0x40ABC9 with eax = 32 bytes written, as the stock loop.
static const DWORD g_sndMonoBack = 0x40ABC9, g_sndDecode = 0x40A880;
static __declspec(naked) void hkSndMonoFold(void)
{
    __asm {
        mov eax, dword ptr [esi + ebp + 12C09Ch]
        imul eax, eax, 96000h
        add eax, ebp
        add eax, ebx
        lea ecx, [eax + esi + 1AC0DDh]
        push ecx
        lea edx, [esp + 40h]
        push edx
        mov ecx, esi
        call dword ptr [g_sndDecode]
        push edi
        mov ecx, dword ptr [esp + 6Ch]
        xor eax, eax
    fold:
        movsx edx, word ptr [esp + eax * 2 + 20h]
        movsx edi, word ptr [esp + eax * 2 + 40h]
        add edx, edi
        sar edx, 1
        mov word ptr [ecx + eax * 2], dx
        inc eax
        cmp eax, 10h
        jl fold
        pop edi
        lock inc dword ptr [g_sndMonoBlocks]
        mov eax, 20h
        jmp dword ptr [g_sndMonoBack]
    }
}

// ---------------------------------------------------------------- Mono: the seq*.pac music folded in the loaded pack
// LoadMusic 0x4092F0 reads a whole seq*.pac (all six installed are 2-channel 16-bit 11025 Hz, at most 2.6 MB) into a
// VirtualAlloc block (pack +0x10F0) and its sound table (12-byte records: offset, size, loop) into pack +0x10A4 (six).
// PlayMusic and Update copy from that block into each 0x80000-byte buffer, so a fold shows within one buffer (about 12 s).
static int SndMusicWav(const BYTE *md, SIZE_T size, DWORD off, DWORD len)  // a 2-channel 16-bit PCM WAV image inside the block
{
    if (off >= size || len <= 0x2C || len > size - off) return 0;
    if (memcmp(md + off, "RIFF", 4) || memcmp(md + off + 8, "WAVE", 4)) return 0;
    return *(const WORD *)(md + off + 0x14) == 1 && *(const WORD *)(md + off + 0x16) == 2 && *(const WORD *)(md + off + 0x22) == 16;
}
static void SndMusicFold(int on, const char *why)
{
    BYTE *md;
    int k, n = 0;
    if (!g_sndMusicOn) return;
    __try {
        md = *(BYTE *volatile *)(SND_PACK + 0x10F0);
        if (!md || md != g_sndMusicData || !g_sndMusicSize) return;  // no music loaded through the hook (yet)
        if (on == g_sndMusicFolded) return;
        if (on) {
            if (!g_sndMusicCopy) {
                g_sndMusicCopy = (BYTE *)VirtualAlloc(NULL, g_sndMusicSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);  // v3.52 SND352-001 (Codex): the documented reserve + commit
                if (!g_sndMusicCopy) {
                    static LONG s_q;
                    if (LogQuota(&s_q, 5)) Log("sound: Mono: no memory for the music's stereo copy (%lu KB): the music stays stereo",
                                               (unsigned long)(g_sndMusicSize >> 10));
                    return;
                }
                memcpy(g_sndMusicCopy, md, g_sndMusicSize);
            }
            for (k = 0; k < 6; ++k) {
                const DWORD off = *(const DWORD *)(SND_PACK + 0x10A4 + 12 * k), len = *(const DWORD *)(SND_PACK + 0x10A4 + 12 * k + 4);
                if (!SndMusicWav(md, g_sndMusicSize, off, len)) continue;
                SndFoldStereo16((short *)(md + off + 0x2C), (len - 0x2C) / 4);
                ++n;
            }
        } else {
            if (!g_sndMusicCopy) return;
            memcpy(md, g_sndMusicCopy, g_sndMusicSize);
        }
        g_sndMusicFolded = on;
        InterlockedIncrement(&g_sndC[SNC_MUSICFOLD]);
        LogV("sound: the music %s (%s; %lu KB%s; playing music follows within its buffer, about 12 s)", on ? "folded to mono" : "back in stereo",
             why, (unsigned long)(g_sndMusicSize >> 10), on ? (n ? "" : "; no stereo entry found") : "");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static LONG s_f;
        g_sndMusicData = NULL;  // nothing more on this block
        if (LogQuota(&s_f, 3)) LogAnomaly("sound", "the music fold faulted (%s): the music stays as it is", why);
    }
}
static void __cdecl SndMusicLoaded(BYTE *pack, int ok)  // after each LoadMusic (the 0x4115E8 wrapper)
{
    MEMORY_BASIC_INFORMATION mbi;
    BYTE *md;
    if (pack != SND_PACK) return;
    if (g_sndMusicCopy) VirtualFree(g_sndMusicCopy, 0, MEM_RELEASE);  // the last load's copy (its block is gone)
    g_sndMusicCopy = NULL;
    g_sndMusicFolded = 0;
    g_sndMusicData = NULL;
    g_sndMusicSize = 0;
    if ((ok & 0xFF) == 0) return;  // a failed load: nothing to fold (a later fold finds no block of ours)
    md = *(BYTE *volatile *)(pack + 0x10F0);
    if (!md || !VirtualQuery(md, &mbi, sizeof mbi) || mbi.BaseAddress != md || mbi.State != MEM_COMMIT) return;
    g_sndMusicData = md;
    g_sndMusicSize = mbi.RegionSize;
    if (SndModeNow() == SND_MODE_MONO && g_sndMode >= 0) SndMusicFold(1, "a music file loaded in Mono");
}
static __declspec(naked) void hkSndLoadMusic(void)  // 4115E8 (call): thiscall LoadMusic(n) (ecx = the pack), ret 4, result in al
{
    __asm {
        push ecx
        push dword ptr [esp + 8]
        mov eax, 4092F0h
        call eax
        pop ecx
        push eax
        push eax
        push ecx
        call SndMusicLoaded
        add esp, 8
        pop eax
        ret 4
    }
}

// v3.119.0 SND3119: a setting changed: everything that plays gets its volume and pan anew, from the values the game set. The frame
// end (the game thread, where the game's own sound code runs), so several changes in one frame are one pass.
typedef HRESULT(__stdcall *SndSetL_t)(void *, LONG);  // IDirectSoundBuffer 15 SetVolume, 16 SetPan
static void SndRedoAsk(const char *what)
{
    g_sndRedoWhy = what;
    InterlockedExchange(&g_sndRedo, 1);
}
static void SndRedoAll(void)
{
    int i, n = 0, pans = 0, left = 0;
    static LONG s_q;
    for (i = 0; i < SND_PACK_SLOTS; ++i) {
        const BYTE *const s = SND_PACK + 0x10F8 + i * 0x40;
        const SndKept k = g_sndKept[i];
        void *const b = *(void *volatile *)(s + 4);
        if (!s[0] || !b) continue;
        if (!k.on || k.buf != b) {  // (its volume never came through a hook: left as it is)
            ++left;
            continue;
        }
        __try {
            if (SUCCEEDED(((SndSetL_t)SND_VTC(b, 15))(b, SndVolOut(k.site, k.raw, k.db, (unsigned)i)))) ++n;
            if (k.hasPan && g_sndPanOn && SUCCEEDED(((SndSetL_t)SND_VTC(b, 16))(b, (unsigned)k.pan > 127 ? SndPanStock2D(k.pan) : g_sndPan2D[k.pan]))) ++pans;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ++left;
        }
    }
    if (LogQuota(&s_q, 60))
        LogV("sound: %s changed: %d playing sound(s) have their volume anew at once, %d their place left and right%s", g_sndRedoWhy, n, pans,
             left ? " (some left as they were)" : "");
}

// ---------------------------------------------------------------- settings
static void SndIniWrite(const char *key, const char *val, const char *what)
{
    if (g_iniFallback) return;
    if (!WritePrivateProfileStringA("Sound", key, val, g_iniPath))
        Log("sound: %s applies now but could not be saved in SH4Refined.ini (error %lu)", what, GetLastError());
}
static void SndApplyEngine(const char *why)  // the Sound byte and the engine's mode follow the Refined mode
{
    const int b = SndModeByte(SndModeNow());
    if (g_sndMode < 0) return;
    if (SND_BYTE != b) SND_BYTE = (BYTE)b;
    if (SND_CACHE != b) {
        LogV("sound: the engine's mode %d -> %d (%s)", SND_CACHE, b, why);
        SND_APPLY(b);
    }
}
static void SndSetMode(int m, const char *why)
{
    const int was = (int)g_sndMode;
    if ((unsigned)m >= SND_MODE_N) return;
    InterlockedExchange(&g_sndMode, m);
    SndRebuild();
    SndApplyEngine(why);
    SndMusicFold(m == SND_MODE_MONO && g_sndMonoFold, why);
    SndTextsDynamic();
    if (was != m) {
        char what[48];
        sprintf_s(what, sizeof what, "Mode %s", kSndModeName[m]);
        SndIniWrite("Mode", kSndModeName[m], what);
        char hp[64] = "";
        if (m == SND_MODE_HEADPHONES)
            sprintf_s(hp, sizeof hp, g_sndPanOn ? ", the other ear at most %d dB down" : ", no pan hook: as Stereo", g_sndFloor / 100);
        Log("sound: Mode %s -> %s (%s): the game's Sound %d (%s)%s", (unsigned)was < SND_MODE_N ? kSndModeName[was] : "-",
            kSndModeName[m], why, SndModeByte(m), kSndByteName[SndModeByte(m)], hp);
    }
}
static void SndSetWidth(int w, const char *why)
{
    const int was = (int)g_sndWidth;
    char t[16];
    if (w < 0 || w > 100) return;
    InterlockedExchange(&g_sndWidth, w);
    SndRebuild();
    SndTextsDynamic();
    if (was == w) return;
    sprintf_s(t, sizeof t, "%d", w);
    SndIniWrite("Width", t, "Stereo Width");
    Log("sound: Stereo Width %d -> %d %% (%s)%s", was, w, why, g_sndPanOn ? "" : " (no pan hook: no effect)");
}
// v3.119.0 REVSTR: the game's twelve area presets (.data 0x601818, 16 bytes each; read by Play2D 0x409CF9 and Play3D 0x409761 and by SdfReverb alone,
// when a sound gets its echo) hold Strong's numbers while Strong is on, and the game's own again when it is not. Kept once, and only when they are
// sane numbers for the effect: else Strong is On (said once).
#define SND_REV_TAB ((volatile float *)(ULONG_PTR)0x601818)
static float g_sndRevOwn[12][4];
static int g_sndRevTab;  // 0 not looked at, 1 kept, -1 not the game's table
static void SndRevTable(int strong)
{
    int i, k;
    __try {
        if (!g_sndRevTab) {
            for (g_sndRevTab = 1, i = 0; i < 12; ++i) {
                for (k = 0; k < 4; ++k) g_sndRevOwn[i][k] = SND_REV_TAB[4 * i + k];
                if (!SndRevSane(g_sndRevOwn[i])) g_sndRevTab = -1;
            }
            if (g_sndRevTab < 0) Log("sound: Room Reverb: the game's table of echoes (0x601818) does not look like one: Strong sounds like On");
        }
        if (g_sndRevTab < 0) return;
        for (i = 0; i < 12; ++i) {
            float s[4];
            SndRevStrong(g_sndRevOwn[i], s);
            for (k = 1; k < 3; ++k) SND_REV_TAB[4 * i + k] = strong ? s[k] : g_sndRevOwn[i][k];  // (the mix and the time)
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_sndRevTab = -1;
    }
}
static void SndRevApply(void)
{
    if (g_sndReverb > 1 || g_sndRevTab > 0) SndRevTable(g_sndReverb > 1);
    InterlockedExchange((volatile LONG *)&g_sndCpuClass, g_sndRevOn && g_sndReverb && g_sndRevProbe == 1 ? 2 : 0);
}
static void SndSetReverb(int on, const char *why)  // 0 Off, 1 On, 2 Strong (v3.119.0 REVSTR)
{
    const int was = (int)g_sndReverb;
    if (on < 0 || on >= SND_REV_N) return;
    InterlockedExchange(&g_sndReverb, on);
    SndRevApply();
    SndTextsDynamic();
    if (was == on) return;
    InterlockedExchange(&g_sndRevFirst, 0);
    if (!strcmp(why, "Options") || !strcmp(why, "floating menu")) InterlockedExchange(&g_sndRevSample, 1);  // (not a discard, not a preset)
    InterlockedExchange(&g_sndRevRedo, 3);  // v3.119.0 SND3119: the playing sounds, once the game has picked the area's preset
    SndIniWrite("Reverb", kSndRevName[on], "Room Reverb");
    Log("sound: Room Reverb %s -> %s (%s): the sound reads of the CPU class see %lu%s", kSndRevName[was], kSndRevName[on], why,
        (unsigned long)g_sndCpuClass, on && g_sndRevProbe == 0 ? " (DirectSound refused the reverb at the start: none)" : "");
}
static void SndSetNight(int n, const char *why)
{
    const int was = (int)g_sndNight;
    if (n < 0 || n >= SND_NIGHT_N) return;
    InterlockedExchange(&g_sndNight, n);
    SndTextsDynamic();
    if (was == n) return;
    SndRedoAsk("Night Mode");  // v3.119.0 SND3119
    SndIniWrite("NightMode", kSndNightName[n], "Night Mode");
    Log("sound: Night Mode %s -> %s (%s)%s", kSndNightName[was], kSndNightName[n], why, g_sndVolOn ? "" : " (no volume hook: no effect)");
}
// v3.73 P1: Voice Volume (v3.119.0 SND3119: a voice that is already playing follows too)
static void SndSetVoice(int v, const char *why)
{
    const int was = (int)g_sndVoice;
    char t[16];
    if (v < 0 || v > 100) return;
    InterlockedExchange(&g_sndVoice, v);
    SndTextsDynamic();
    if (was == v) return;
    SndRedoAsk("Voice Volume");
    sprintf_s(t, sizeof t, "%d", v);
    SndIniWrite("VoiceVolume", t, "Voice Volume");
    Log("sound: Voice Volume %d -> %d %% (%s)%s", was, v, why, g_sndVolOn ? "" : " (no volume hook: no effect)");
}
// the voices' slot map: built from the pack's own table (SndPack +0x0, 355 entries) at the first frame, again when the table's
// fingerprint changes (checked about once a second); the hooks read the live copy only. Frame-end work (inside its __try).
static void SndVoiceMapTick(int force)
{
    const SndPackEnt *const tab = (const SndPackEnt *)SND_PACK;
    SndVoiceMap *t;
    unsigned fp;
    int n;
    if (!g_sndVolOn) return;
    if (!force && ++g_sndVmTick < 60) return;
    g_sndVmTick = 0;
    if (*(volatile int *)(SND_PACK + 0x1FF8) != SND_PACK_ENTRIES) return;  // the pack is not the 355-entry sound.pac (yet)
    fp = SndPackFinger(tab, SND_PACK_ENTRIES);
    if (g_sndVmap && g_sndVmap->fp == fp) return;
    t = g_sndVmap == &g_sndVmA ? &g_sndVmB : &g_sndVmA;
    n = SndVoiceBuild(t, tab, SND_PACK_ENTRIES);
    memset(g_sndClip, 0, sizeof g_sndClip);  // v3.119.0 SND3119: another table: the loudness measured again
    InterlockedExchangePointer((PVOID volatile *)&g_sndVmap, t);
    if (!g_sndVmInfo || t->dropped)
        Log("sound: Voice Volume: %d of %d voice entries found in sound.pac's table (%d left out: same offsets as another sound), "
            "table %08X; Voice Volume %d %%", n, SND_VOICE_ENTRIES_N, t->dropped, fp, (int)g_sndVoice);
    g_sndVmInfo = 1;
}
// v3.56 SD356: Background. The flags' second byte at the four buffer sites (one byte each: a single store, so the game's
// sound code, on the game thread, sees the old or the new flags, never a mix); Poke listed the sites at the install.
// v3.56 MERGE (Codex SD356-001): all four or none. A site that cannot be made writable rolls back the ones already
// changed to the previous mode's byte, and the caller keeps the previous mode (the row and the log say the old value).
// v3.56 MERGE (Codex SD356-002): a write counts only if the byte reads back AND the page's protection is restored; the
// rollback is checked the same way and all four bytes are read back. SndBgWrite: 1 = all four in the new mode, 0 = all
// four back in the previous mode, -1 = a mix it could not undo (the caller turns Background off for the session).
static BYTE *SndBgAt(int i) { return (BYTE *)(ULONG_PTR)(kSndBgSites[i].va + kSndBgSites[i].at); }
static int SndBgPut(BYTE *p, BYTE b)
{
    DWORD old, back;
    int ok;
    if (*p == b) return 1;
    if (!VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old)) return 0;
    if (!PatchGate(p, 1)) { VirtualProtect(p, 1, old, &back); return 0; }  // v3.72 FIX (R372-001): Init faulted: no write
    *(volatile BYTE *)p = b;
    ok = VirtualProtect(p, 1, old, &back) != 0;
    FlushInstructionCache(GetCurrentProcess(), p, 1);
    return ok && *p == b;
}
static int SndBgAll(BYTE b)
{
    int i;
    for (i = 0; i < 4; ++i)
        if (*SndBgAt(i) != b) return 0;
    return 1;
}
static int SndBgWrite(int play, int prev)
{
    int i, j;
    for (i = 0; i < 4; ++i) {
        BYTE *const p = SndBgAt(i);
        const int ok = SndBgPut(p, SndBgByte(play));
        const DWORD err = ok ? 0 : GetLastError();
        if (ok) continue;
        {
            static LONG s_q;
            if (LogQuota(&s_q, 5)) LogAnomaly("sound", "Background: %08lX could not be written cleanly (error %lu): rolling back to %s",
                                              (unsigned long)(ULONG_PTR)p, err, kSndBgName[prev]);
        }
        for (j = 0; j <= i; ++j)
            SndBgPut(SndBgAt(j), SndBgByte(prev));
        return SndBgAll(SndBgByte(prev)) ? 0 : -1;
    }
    return SndBgAll(SndBgByte(play)) ? 1 : -1;
}
static void SndSetBg(int v, const char *why)
{
    const int was = (int)g_sndBg, sess = g_sndSessOk != 0;  // v3.58 SD358: the sites follow (mode, session), SndBgSitesPlay
    const int nowPlay = g_sndBgOn && SndBgAll(SndBgByte(1)), toPlay = SndBgSitesPlay(v, sess && !g_sndBgSyncOff);
    int r;
    if (v < 0 || v >= SND_BG_N) return;
    r = g_sndBgOn && toPlay != nowPlay ? SndBgWrite(toPlay, nowPlay) : 1;
    if (r < 0) {  // v3.56 MERGE (Codex SD356-002): a mix: Background is off for the session, the sites as they are logged
        g_sndBgOn = 0;
        SndTextsDynamic();
        LogAnomaly("sound", "Background: the buffer sites could not be set to %s nor rolled back to %s: now %02X %02X %02X %02X "
                   "(%02X = Mute, %02X = Play); Background is off for this session (%s)", kSndBgName[v], kSndBgName[was],
                   *SndBgAt(0), *SndBgAt(1), *SndBgAt(2), *SndBgAt(3), SndBgByte(0), SndBgByte(1), why);
        return;
    }
    if (r == 0) {  // v3.56 MERGE (Codex SD356-001): not applied: keep the old mode
        SndTextsDynamic();
        Log("sound: Background stays %s (%s): the buffer sites could not be changed to %s", kSndBgName[was], why, kSndBgName[v]);
        return;
    }
    InterlockedExchange(&g_sndBg, v);
    SndTextsDynamic();
    if (was == v) return;
    SndIniWrite("Background", kSndBgName[v], "Background");
    Log("sound: Background %s -> %s (%s): %s", kSndBgName[was], kSndBgName[v], why,
        sess && !g_sndBgSyncOff && g_sndBgOn  // v3.58 SD358: by the sound session: every sound at once, either way
            ? (v ? "every sound goes on while another window is in front, also the ones playing (the sound session is not muted)"
                 : "every sound is silent while another window is in front, also the ones playing (Refined mutes the game's sound "
                   "session, the keep-awake tone included)")
        : !g_sndBgOn ? "no buffer sites this session: the game's own (muted while another window is in front)"
        : v ? "sounds that start from now on go on while another window is in front (DirectSound's global focus); the ones playing "
              "keep theirs until they end"
            : "sounds that start from now on are muted while another window is in front (the game's own); the ones playing keep "
              "theirs until they end");
}
// v3.58 SD358: the buffer sites follow (Background, the session): Play while Refined mutes by the session (or Background
// Play), the game's own byte for Mute without a session. The frame end (the game thread), each focus look.
static void SndBgSync(void)
{
    int play, r;
    static LONG s_q;
    if (!g_sndBgOn || g_sndBgSyncOff) return;
    play = SndBgSitesPlay((int)g_sndBg, g_sndSessOk != 0);
    if (SndBgAll(SndBgByte(play))) return;
    r = SndBgWrite(play, !play);
    if (r < 0) {
        g_sndBgOn = 0;
        SndTextsDynamic();
        LogAnomaly("sound", "Background: the buffer sites could not follow the sound session (now %02X %02X %02X %02X): Background is off "
                   "for this session", *SndBgAt(0), *SndBgAt(1), *SndBgAt(2), *SndBgAt(3));
        return;
    }
    if (r == 0) {
        g_sndBgSyncOff = 1;
        Log("sound: background: the buffer sites could not be set to %s: they keep the Background mode's own byte this session",
            play ? "Play" : "Mute");
        return;
    }
    if (LogQuota(&s_q, 10))
        Log("sound: background: the buffer sites now %s (%s)", play ? "Play" : "Mute",
            play && !g_sndBg ? "Background Mute by the sound session: DirectSound's own focus rule is not needed"
            : play ? "Background Play" : "Background Mute without a sound session: DirectSound's own focus rule mutes sounds that start "
                                         "from now on");
}
static void SndReadIni(void)
{
    char t[64];
    int v;
    g_sndOn = GetPrivateProfileIntA("Sound", "Enabled", 1, g_iniPath) != 0;
    // Mode: read raw (IniStr would add a missing key with its default): missing = the first start, from the save's byte
    GetPrivateProfileStringA("Sound", "Mode", "\x01", t, sizeof t, g_iniPath);
    if (g_iniCreated || g_iniFallback || !strcmp(t, "\x01")) {
        g_sndMigrate = 1;
    } else if ((v = SndParseMode(t)) < 0) {
        g_sndMigrate = 2;
        strcpy_s(g_sndModeRaw, sizeof g_sndModeRaw, t);
    } else {
        g_sndMode = v;
    }
    IniStr("Sound", "Width", t, sizeof t);
    if ((v = SndParseWidth(t)) < 0) Log("sound: [Sound] Width=\"%s\" is not 0 to 100: 100", t), v = 100;
    g_sndWidth = v;
    IniStr("Sound", "Reverb", t, sizeof t);
    if ((v = SndParseRev(t)) < 0) Log("sound: [Sound] Reverb=\"%s\" is not Off / On / Strong: On", t), v = 1;
    g_sndReverb = v;
    IniStr("Sound", "NightMode", t, sizeof t);
    if ((v = SndParseNight(t)) < 0) Log("sound: [Sound] NightMode=\"%s\" is not Off / Low / High: Off", t), v = 0;
    g_sndNight = v;
    g_sndVoiceTrace = g_iniFallback ? 0 : GetPrivateProfileIntA("Sound", "VoiceTrace", 0, g_iniPath) == 1;  // v3.74.0 VT374 (hidden)
    IniStr("Sound", "VoiceVolume", t, sizeof t);  // v3.73 P1: 0 .. 100, as Width (a number, "%" allowed)
    if ((v = SndParseWidth(t)) < 0) Log("sound: [Sound] VoiceVolume=\"%s\" is not 0 to 100: 100", t), v = 100;
    g_sndVoice = v;
    GetPrivateProfileStringA("Sound", "PanLaw", "Smooth", t, sizeof t, g_iniPath);  // hidden
    g_sndLawStock = !_stricmp(t, "Stock");
    if (!g_sndLawStock && _stricmp(t, "Smooth")) Log("sound: [Sound] PanLaw=\"%s\" is not Smooth / Stock: Smooth", t);
    v = GetPrivateProfileIntA("Sound", "HeadphonesFloor", SND_FLOOR_DEF / 100, g_iniPath);  // hidden, dB
    if (v < SND_FLOOR_MIN / 100 || v > SND_FLOOR_MAX / 100) {
        Log("sound: [Sound] HeadphonesFloor=%d is not 6 to 12 (dB): %d", v, SND_FLOOR_DEF / 100);
        v = SND_FLOOR_DEF / 100;
    }
    g_sndFloor = v * 100;
    g_sndMonoFold = GetPrivateProfileIntA("Sound", "MonoFold", 1, g_iniPath) != 0;  // hidden
    IniStr("Sound", "Background", t, sizeof t);  // v3.56 SD356
    if ((v = SndParseBg(t)) < 0) Log("sound: [Sound] Background=\"%s\" is not Mute / Play: Mute", t), v = SND_BG_MUTE;
    g_sndBg = v;
    g_sndKeepOn = GetPrivateProfileIntA("Sound", "KeepAwake", 1, g_iniPath) != 0;  // v3.56 SD356: hidden
    v = GetPrivateProfileIntA("Sound", "KeepAwakeLevel", SND_KA_LEVEL_DEF, g_iniPath);  // hidden, of 32767
    if (!SndKeepLevelOk(v)) {
        Log("sound: [Sound] KeepAwakeLevel=%d is not 0 to %d: %d", v, SND_KA_LEVEL_MAX, SND_KA_LEVEL_DEF);
        v = SND_KA_LEVEL_DEF;
    }
    g_sndKeepLevel = v;
    g_sndDevWatch = GetPrivateProfileIntA("Sound", "DeviceWatch", 1, g_iniPath) != 0;  // hidden
    g_sndZeroOn = GetPrivateProfileIntA("Sound", "ZeroSilent", 1, g_iniPath) != 0;     // v3.58 SD358: hidden
    g_sndSessOn = GetPrivateProfileIntA("Sound", "SessionMute", 1, g_iniPath) != 0;    // v3.58 SD358: hidden
    g_sndGuardOn = GetPrivateProfileIntA("Sound", "LostDeviceGuard", 1, g_iniPath) != 0;  // v3.59 SD359: hidden
    g_sdFrontAll = GetPrivateProfileIntA("Sound", "FrontUnmuteAll", 1, g_iniPath) != 0;  // v3.61 SD361: hidden (0 = only Refined's own, as v3.60)
    SdvReadIni();  // v3.60 SD360: [Sound] Device / DeviceName; hidden AudioDevice, FollowDevice, FollowSettle
}

// ---------------------------------------------------------------- v3.59 SD359: the lost-device guard (snddummy_sim.h)
// The game makes every sound buffer through IDirectSound8::CreateSoundBuffer (vtbl +0x0C) and never tests the result: on a
// lost device (DSERR_BUFFERLOST, the buffer NULL) it reads through NULL at once (LOGCHECK_v358.md section 1: the 22:48
// crash at 0x40A1E5, PlayMusic restarting the music layers after a pause, 7 s after the headset went away). At the four
// create sites the call and the load of the buffer behind it (`FF 51 0C` + `mov reg,[esp+N]`, 7 bytes) become a call to a
// stub + 2 nops: the stub makes the real call (once more if it failed) and, when there is still no buffer, hands out a
// silent stand-in (snddummy_sim.h), then does the displaced load and returns to the next instruction. The game plays on
// without sound instead of going down. Play2D / Play3D: Playable Eileen v1.22.1+ guards the same two sites itself (its
// SndGuard2D / SndGuard3D skip the sound): its guard is left in place (SdbSiteOwner); PlayMusic and the streams are Refined's.
static int g_sndGuardIn[SDB_SITE_N];         // the site is Refined's guard
static int g_sndGuardPe[SDB_SITE_N];         // the site is Playable Eileen's own guard (Play2D / Play3D)
static int g_sndGuardWait;                   // Play2D / Play3D wait for the first frame (Playable Eileen is loaded)
static volatile LONG g_sndGone[SDB_SITE_N];  // stand-ins handed out, by site
static volatile LONG g_sndGoneFirst, g_sndRetryOk;
static LONG g_sndGoneShown;                  // the count of the last count line
static const char *const kSndGuardWhere[SDB_SITE_N] = { "Play2D 0x409530", "Play3D 0x409A30", "PlayMusic 0x40A080",
                                                         "the streams' CreateBuffer 0x40A6D0" };
static const DWORD kSndCrVa[SDB_SITE_N] = { 0x409691, 0x409BC5, 0x40A1DE, 0x40A797 };
static const BYTE kSndCr[SDB_SITE_N][7] = {
    { 0xFF, 0x51, 0x0C, 0x8B, 0x44, 0x24, 0x18 },  // call [ecx+0Ch]; mov eax,[esp+18h]  (then 0x409698 mov edx,[eax])
    { 0xFF, 0x51, 0x0C, 0x8B, 0x44, 0x24, 0x14 },  // call [ecx+0Ch]; mov eax,[esp+14h]  (then 0x409BCC mov ecx,[eax])
    { 0xFF, 0x51, 0x0C, 0x8B, 0x4C, 0x24, 0x14 },  // call [ecx+0Ch]; mov ecx,[esp+14h]  (then 0x40A1E5 mov edx,[ecx]: the crash)
    { 0xFF, 0x51, 0x0C, 0x8B, 0x4C, 0x24, 0x40 },  // call [ecx+0Ch]; mov ecx,[esp+40h]  (the cookie; then 0x40A79E xor ecx,[esp+44h])
};
static const BYTE kSndCrNext[SDB_SITE_N][4] = { { 0x8B, 0x10 }, { 0x8B, 0x08 }, { 0x8B, 0x11 }, { 0x33, 0x4C, 0x24, 0x44 } };
static const int kSndCrNextLen[SDB_SITE_N] = { 2, 2, 2, 4 };
typedef HRESULT(__stdcall *SndCreateG_t)(void *, const SdbDesc *, void **, void *);
// the stub's C side (the game thread, or whoever starts a sound): the game's buffer, or a stand-in; returns the hr the game
// gets in eax (nothing reads it: Play2D / Play3D / PlayMusic overwrite eax, the streams' CreateBuffer returns 0)
static HRESULT __stdcall SndCreateC(void *ds, const SdbDesc *d, void **pp, void *outer, int site)
{
    HRESULT hr = E_UNEXPECTED, hr2 = E_UNEXPECTED;
    int faulted = 0;
    if ((unsigned)site >= SDB_SITE_N) site = SDB_SITE_2D;
    if (!pp) return E_POINTER;  // (never: every site passes its own variable)
    __try {
        hr = ((SndCreateG_t)SND_VTC(ds, 3))(ds, d, pp, outer);
        if (SdbDecide(hr, *pp) == SDB_REAL) return hr;
        *pp = NULL;  // a failure that left a pointer: not trusted (not used, not released)
        hr2 = ((SndCreateG_t)SND_VTC(ds, 3))(ds, d, pp, outer);  // once more (a passing state of the device)
        if (SdbDecide(hr2, *pp) == SDB_REAL) {
            static LONG s_q;
            InterlockedIncrement(&g_sndRetryOk);
            if (LogQuota(&s_q, 5))
                Log("sound: CreateSoundBuffer failed in %s (hr %08lX): the second try made it", kSndGuardWhere[site], (unsigned long)hr);
            return hr2;
        }
        *pp = NULL;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faulted = 1;
    }
    *pp = SdbMake(d);
    InterlockedIncrement(&g_sndGone[site]);
    if (InterlockedExchange(&g_sndGoneFirst, 1) == 0) {
        DWORD fl = 0, by = 0, rate = 0;
        WORD ch = 0, bits = 0;
        __try {
            if (d) fl = d->flags, by = d->bytes;
            if (d && d->wfx) ch = d->wfx->ch, rate = d->wfx->rate, bits = d->wfx->bits;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        Log("sound: the device is gone: CreateSoundBuffer %s in %s (hr %08lX%s, again %08lX; flags %08lX, %lu bytes, %u ch %lu Hz %u-bit): "
            "a silent stand-in buffer instead of the stock crash; the game plays on without sound (restart the game to hear it again)",
            faulted ? "faulted" : "failed", kSndGuardWhere[site], (unsigned long)hr, hr == (HRESULT)0x88780096 ? " DSERR_BUFFERLOST" : "",
            (unsigned long)hr2, (unsigned long)fl, (unsigned long)by, ch, (unsigned long)rate, bits);
    }
    return S_OK;
}
// the stubs (snddummy_sim.h SDB_STUB; test\snddummy_test.c runs the same text at mock sites): the displaced load at its
// offset + 14h (the return address and the four arguments still on the stack)
SDB_STUB(hkSndCr2D, 0, eax, 2Ch, SndCreateC)      // 409691: was call [ecx+0Ch]; mov eax,[esp+18h]
SDB_STUB(hkSndCr3D, 1, eax, 28h, SndCreateC)      // 409BC5: was call [ecx+0Ch]; mov eax,[esp+14h]
SDB_STUB(hkSndCrMusic, 2, ecx, 28h, SndCreateC)   // 40A1DE: was call [ecx+0Ch]; mov ecx,[esp+14h]
SDB_STUB(hkSndCrStream, 3, ecx, 54h, SndCreateC)  // 40A797: was call [ecx+0Ch]; mov ecx,[esp+40h]
static void *const kSndCrHook[SDB_SITE_N] = { (void *)hkSndCr2D, (void *)hkSndCr3D, (void *)hkSndCrMusic, (void *)hkSndCrStream };
// ---------------------------------------------------------------- install (DllMain; all or nothing per group, rollback)
typedef struct { DWORD va; int len; BYTE b[12], stock[12]; } SndPatch;
static void SndCall(SndPatch *p, DWORD va, BYTE op, const void *to, int len, const BYTE *stock)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    p->va = va, p->len = len;
    memcpy(p->stock, stock, len);
    memset(p->b, 0x90, sizeof p->b);
    p->b[0] = op;
    memcpy(p->b + 1, &rel, 4);
}
static void SndOperand(SndPatch *p, DWORD va, const BYTE *stock, int len, int at)  // an absolute operand -> &g_sndCpuClass
{
    const DWORD a = (DWORD)(ULONG_PTR)&g_sndCpuClass;
    p->va = va, p->len = len;
    memcpy(p->stock, stock, len);
    memcpy(p->b, stock, len);
    memcpy(p->b + at, &a, 4);
}
static int SndApplySet(const SndPatch *p, int n, const char *what)
{
    int i, j;
    for (i = 0; i < n; ++i)
        if (memcmp((const void *)(ULONG_PTR)p[i].va, p[i].stock, p[i].len)) {
            const BYTE *q = (const BYTE *)(ULONG_PTR)p[i].va;
            Log("sound: %s: %08lX is not the GOG v7 code (%02X %02X %02X %02X ...; another mod?): not installed", what, p[i].va,
                q[0], q[1], q[2], q[3]);
            return 0;
        }
    for (i = 0; i < n; ++i)
        if (!Poke(p[i].va, p[i].b, p[i].len) || memcmp((const void *)(ULONG_PTR)p[i].va, p[i].b, p[i].len)) {
            for (j = i; j >= 0; --j) Poke(p[j].va, p[j].stock, p[j].len);
            LogAnomaly("sound", "%s: %08lX could not be written: the set is rolled back", what, p[i].va);
            return 0;
        }
    return 1;
}
#include "sndscene.inc"  // v3.102.0 VOX: the cutscenes' and films' volume
// 1 = va holds a call into Playable Eileen's dsound.dll (its own sound guard at Play2D / Play3D)
static int SndCrIntoPe(DWORD va)
{
    const BYTE *const p = (const BYTE *)(ULONG_PTR)va;
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    DWORD lo = 0, hi = 0, to;
    if (!ds || p[0] != 0xE8 || !HasExport(ds, "SH4PE_Patches")) return 0;
    CamModRange(ds, &lo, &hi);
    to = va + 5 + *(const DWORD *)(p + 1);
    return to >= lo && to < hi;
}
// at the install (first = 0) and, for Play2D / Play3D while Playable Eileen is loaded, again at the first frame (first = 1)
static void SndGuardInstall(int first)
{
    SndPatch p[SDB_SITE_N];
    int idx[SDB_SITE_N], n = 0, i, ok;
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    const int pe = ds && HasExport(ds, "SH4PE_Patches");
    char what[240], other[96];
    const char *kinds[2];
    other[0] = 0;
    for (i = first ? SDB_SITE_2D : 0; i < (first ? SDB_SITE_MUSIC : SDB_SITE_N); ++i) {
        const BYTE *const at = (const BYTE *)(ULONG_PTR)kSndCrVa[i];
        const int stock = !memcmp(at, kSndCr[i], 7) && !memcmp(at + 7, kSndCrNext[i], kSndCrNextLen[i]);
        const int own = i <= SDB_SITE_3D ? SdbSiteOwner(stock, SndCrIntoPe(kSndCrVa[i]), pe, first) : stock ? SDG_OURS : SDG_OTHER;
        if (own == SDG_PE) g_sndGuardPe[i] = 1;
        else if (own == SDG_WAIT) g_sndGuardWait = 1;
        else if (own == SDG_OTHER) {
            if (!other[0]) sprintf_s(other, sizeof other, "; %08lX is not the GOG v7 code (%02X %02X %02X ...; another mod?): not guarded",
                                     kSndCrVa[i], at[0], at[1], at[2]);
        } else {
            SndCall(&p[n], kSndCrVa[i], 0xE8, kSndCrHook[i], 7, kSndCr[i]);
            idx[n++] = i;
        }
    }
    if (first) g_sndGuardWait = 0;
    ok = n ? SndApplySet(p, n, "lost-device guard (the create sites)") : 0;
    for (i = 0; i < n; ++i) g_sndGuardIn[idx[i]] = ok;
    for (i = SDB_SITE_2D; i <= SDB_SITE_3D; ++i)
        kinds[i] = g_sndGuardIn[i] ? "Refined's" : g_sndGuardPe[i] ? "Playable Eileen's own guard (it skips the sound)"
                 : g_sndGuardWait ? "at the first frame (Playable Eileen is loaded: its own guard may take it)" : "NOT guarded";
    if (!strcmp(kinds[0], kinds[1])) sprintf_s(what, sizeof what, "Play2D 00409691 / Play3D 00409BC5 %s", kinds[0]);
    else sprintf_s(what, sizeof what, "Play2D 00409691 %s, Play3D 00409BC5 %s", kinds[0], kinds[1]);
    if (first)
        Log("sound: lost-device guard: at the first frame: %s%s", what, other);
    else
        Log("sound: lost-device guard: PlayMusic 0040A1DE %s, the streams 0040A797 %s; %s%s: a CreateSoundBuffer that fails (the sound "
            "device gone, a headset switched off) gives the game a silent stand-in buffer instead of the stock crash",
            g_sndGuardIn[SDB_SITE_MUSIC] ? "in" : "NOT IN", g_sndGuardIn[SDB_SITE_STREAM] ? "in" : "NOT IN", what, other);
}
// the count (the minute tick while it grows, and at the window's close)
static void SndGoneLine(const char *when)
{
    const LONG a = g_sndGone[0], b = g_sndGone[1], c = g_sndGone[2], s = g_sndGone[3], all = a + b + c + s;
    static LONG s_q;
    if (all == g_sndGoneShown || !LogQuota(&s_q, 120)) return;
    g_sndGoneShown = all;
    Log("sound: the device is gone: %ld sound(s) made silent (2D %ld, 3D %ld, music %ld, streams %ld; %ld stand-in(s) held now, %ld "
        "shared; %s)", all, a, b, c, s, g_sdbLive, g_sdbSpareUses, when);
}

static void SndInstall(void)
{
    static const BYTE kPan2D[9] = { 0x83, 0xC1, 0xC1, 0x69, 0xC9, 0x9C, 0x00, 0x00, 0x00 };
    static const BYTE kPanStr[6] = { 0x69, 0xC0, 0x9A, 0x02, 0x00, 0x00 };
    static const BYTE kVolEcx[5] = { 0x50, 0x51, 0xFF, 0x52, 0x3C }, kVolEsi[5] = { 0x50, 0x56, 0xFF, 0x57, 0x3C };
    static const BYTE kRev1[6] = { 0x8B, 0x3D, 0x40, 0x4F, 0xED, 0x00 }, kRev2[6] = { 0x83, 0x3D, 0x40, 0x4F, 0xED, 0x00 };
    static const BYTE kRev3[5] = { 0xA1, 0x40, 0x4F, 0xED, 0x00 };
    static const BYTE kMono[6] = { 0x8B, 0x4C, 0x24, 0x68, 0x33, 0xC0 }, kMusic[5] = { 0xE8, 0x03, 0x7D, 0xFF, 0xFF };
    // what the hooks call or rely on (checked, never written)
    static const Site kCallee[] = {
        { 0x56C420, { 0xA1, 0x58, 0x66, 0x3D, 0x01, 0x56, 0x8B, 0x74, 0x24, 0x08, 0x3B, 0xC6 }, 12 },  // the Sound apply
        { 0x40A880, { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x53 }, 7 },                                // DecodeBlock
        { 0x4092F0, { 0x83, 0xEC, 0x78, 0xA1, 0xB8, 0x2F, 0x6A, 0x00 }, 8 },                          // LoadMusic
        { 0x40AB45, { 0x83, 0x3E, 0x00, 0x75, 0x23 }, 5 },                                            // Decode: mode == 0?
        { 0x40AB6D, { 0x8B, 0x84, 0x2E, 0x9C, 0xC0, 0x12, 0x00, 0x69, 0xC0, 0x00, 0x60, 0x09, 0x00, 0x03, 0xC5, 0x03, 0xC3,
                      0x8D, 0x8C, 0x30, 0xDD, 0xC0, 0x1A, 0x00, 0x51, 0x8D, 0x54, 0x24, 0x40, 0x52, 0x8B, 0xCE }, 32 },  // its right decode
        // v3.64 HS364: by length + MD5 (with 0040AB45 / 0040AB4A / 0040AB6D the checks in a row would spell the stock code)
        { 0x40AB4E, { 0 }, 31, "3970e2df1321884cc9bc57b9d62821a2" },  // the left-only loop (xor eax,eax .. mov eax,20h / jmp 40ABC9)
        { 0x40ABC9, { 0x8B, 0x54, 0x24, 0x14, 0x8B, 0x4C, 0x24, 0x68, 0x03, 0xD0 }, 10 },                 // its tail
    };
    SndPatch p[4];
    int i, calleeOk = 1, strOk = 1, musOk = 1;
    SndReadIni();
    if (!g_sndOn) {
        Log("sound: [Sound] Enabled=0: the game's own sound and Sound row (no Refined sound site)");
        return;
    }
    if (g_sndGuardOn) SndGuardInstall(0);  // v3.59 SD359: the lost-device guard (needs nothing else of this file)
    else Log("sound: lost-device guard: off ([Sound] LostDeviceGuard=0): a sound device that goes away crashes the game, as the stock game does");
    SdvSiteInstall();  // v3.60 SD360: the start's DirectSoundCreate8 0x40C10C opens the Audio Device
    for (i = 0; i < (int)(sizeof kCallee / sizeof kCallee[0]); ++i)
        if (!SiteOk(&kCallee[i])) {
            Log("sound: %08lX is not the GOG v7 code (another mod?)%s", kCallee[i].va,
                i == 0 ? "" : i == 2 ? ": no Mono music fold" : ": no Mono stream fold");
            if (i == 0) calleeOk = 0;  // without the apply the mode row cannot switch the engine
            else if (i == 2) musOk = 0;  // LoadMusic (the music fold's wrapper calls it)
            else strOk = 0;  // DecodeBlock and the decoder's frame the stream fold relies on
        }
    if (!calleeOk) {
        g_sndOn = 0;
        Log("sound: the game's Sound apply 0056C420 differs: no Refined sound (the stock Sound row stays)");
        return;
    }
    SndRebuild();
    SndTexts();
    if (!g_sndLawStock) {
        SndCall(&p[0], 0x4090BD, 0xE8, hkSndPan2D, 9, kPan2D);
        SndCall(&p[1], 0x40B617, 0xE8, hkSndPanStr, 6, kPanStr);
        g_sndPanOn = SndApplySet(p, 2, "pan law (004090BD / 0040B617)");
    }
    SndCall(&p[0], 0x4090A6, 0xE8, hkSndVol2D, 5, kVolEcx);
    SndCall(&p[1], 0x409285, 0xE8, hkSndVol3D, 5, kVolEsi);
    SndCall(&p[2], 0x40B5E7, 0xE8, hkSndVolStr, 5, kVolEcx);
    g_sndVolOn = SndApplySet(p, 3, "volume (004090A6 / 00409285 / 0040B5E7)");
    if (g_sndVolOn) {  // v3.74 VO374: Play3D's first volume for Voice Volume (the stub reads ebp / ebx: what sets them is checked, never written)
        static const Site kP3D[3] = {
            { 0x409A41, { 0x8B, 0xD9 }, 2 },                                // mov ebx,ecx (the SndPack)
            { 0x409A6E, { 0x8D, 0x2C, 0x18 }, 3 },                          // lea ebp,[eax+ebx] (the slot's base)
            { 0x40A008, { 0x8B, 0xB5, 0xFC, 0x10, 0x00, 0x00 }, 6 },        // mov esi,[ebp+10FCh] (the slot's buffer, pushed at the site)
        };
        if (SiteOk(&kP3D[0]) && SiteOk(&kP3D[1]) && SiteOk(&kP3D[2])) {
            SndCall(&p[0], 0x40A01F, 0xE8, hkSndVolP3D, 5, kVolEsi);
            g_sndVolP3DOn = (unsigned)SndApplySet(p, 1, "Voice Volume: Play3D's first volume (0040A01F)");
        }
        Log("sound: Voice Volume: Play3D's first volume (0040A01F, every 3D sound and in Surround the player's voices) %s",
            g_sndVolP3DOn ? "in" : "NOT IN (Play3D is not the GOG v7 code): a 3D voice keeps its level until the game sets it again");
    }
    if (g_sndVolOn) {  // v3.94.0 VOICE: ApplyVolume's own read of the channel's id (esi = this + r * 0x1AC0C8; cmp [esi+12C028h], 2774h)
        static const Site kStrId = { 0x40B550, { 0x8B, 0x44, 0x24, 0x04, 0x69, 0xC0, 0xC8, 0xC0, 0x1A, 0x00, 0x56, 0x57, 0x8B, 0xF9, 0x8D, 0x34,
                                                 0x38, 0x81, 0xBE, 0x28, 0xC0, 0x12, 0x00, 0x74, 0x27, 0x00, 0x00 }, 27 };
        g_sndVoiceStrOk = SiteOk(&kStrId);
        Log("sound: Voice Volume: the streams that hold speech alone (0040B5E7, %d groups) %s", SND_VOICE_STREAMS_N,
            g_sndVoiceStrOk ? "in" : "NOT IN (0040B550 is not the GOG v7 code)");
        SndSceneInstall();  // v3.102.0 VOX
    }
    if (g_sndVolOn && g_sndZeroOn) {  // v3.58 SD358: Volume 0 = silent (the hooks above; what they read is checked here)
        static const Site kZero2D = { 0x40908E, { 0xEB, 0x04, 0x8B, 0x44, 0x24, 0x10, 0x8B, 0x4C, 0x24, 0x0C, 0xC1, 0xE1, 0x06, 0x8D, 0xB4,
                                                  0x39, 0xFC, 0x10, 0x00, 0x00, 0x8B, 0x0E, 0x8B, 0x11 }, 24 };  // to 0x4090A6: raw = [esp+10h]
        static const Site kZeroStr[3] = {
            { 0x40B550, { 0x8B, 0x44, 0x24, 0x04, 0x69, 0xC0, 0xC8, 0xC0, 0x1A, 0x00, 0x56, 0x57, 0x8B, 0xF9, 0x8D, 0x34, 0x38, 0x81, 0xBE,
                          0x28, 0xC0, 0x12, 0x00, 0x74, 0x27, 0x00, 0x00 }, 27 },  // esi = this + r * 0x1AC0C8, edi = this; the 0x2774 test
            { 0x40B58F, { 0x83, 0x3F, 0x02, 0x8B, 0x86, 0x10, 0xC0, 0x12, 0x00 }, 9 },                      // the level at +0x12C010
            { 0x40B5DF, { 0x8B, 0x8E, 0xD0, 0x80, 0x2D, 0x00, 0x8B, 0x11 }, 8 },                             // the buffer at +0x2D80D0
        };
        static const Site kStrSet = { 0x40B2D0, { 0x8B, 0x44, 0x24, 0x04, 0x69, 0xC0, 0xC8, 0xC0, 0x1A, 0x00, 0x03, 0xC1, 0x8B, 0x4C, 0x24,
                                                  0x08, 0xC6, 0x80, 0x0E, 0xC0, 0x12, 0x00, 0x01, 0x89, 0x88, 0x10, 0xC0, 0x12, 0x00,
                                                  0xC2, 0x08, 0x00 }, 32 };  // SndVoice::SetVolume(r, vol), whole
        g_sndZero2DOk = SiteOk(&kZero2D);
        g_sndZeroStrOk = SiteOk(&kZeroStr[0]) && SiteOk(&kZeroStr[1]) && SiteOk(&kZeroStr[2]);
        if (g_sndZeroStrOk && SiteOk(&kStrSet)) {
            SndCall(&p[0], 0x40B2E7, 0xE8, hkSndStrSet, 6, kStrSet.stock + 0x17);
            g_sndStrSetOn = SndApplySet(p, 1, "Volume 0 = silent: the streams' set level (0040B2E7)");
        }
        Log("sound: volume 0: silent: the game's own 0 (Music / Effects Volume 0, a pause's master 0) reached DirectSound as -60 dB "
            "(its attenuation's floor; -40 dB with Night Mode High); now DirectSound's silence: 2D sounds and the music %s, streams %s "
            "(the fading stream 0x2774 %s), 3D sounds in",
            g_sndZero2DOk ? "in (004090A6)" : "NOT IN (00409090 is not the GOG v7 code)",
            g_sndZeroStrOk ? "in (0040B5E7)" : "NOT IN (0040B550 is not the GOG v7 code)",
            g_sndStrSetOn ? "by its set level, 0040B2E7" : "NOT IN: it keeps fading up to 0 dB");
    } else {
        Log("sound: volume 0: %s", !g_sndZeroOn ? "off ([Sound] ZeroSilent=0): the game's own (its 0 plays at -60 dB)"
                                                : "NOT IN (no volume hooks): the game's own (its 0 plays at -60 dB)");
    }
    SndOperand(&p[0], 0x409AD0, kRev1, 6, 2);
    SndOperand(&p[1], 0x409C63, kRev2, 6, 2);
    SndOperand(&p[2], 0x41076F, kRev3, 5, 1);
    SndOperand(&p[3], 0x4125DA, kRev2, 6, 2);
    g_sndRevOn = SndApplySet(p, 4, "Room Reverb (00409AD0 / 00409C63 / 0041076F / 004125DA)");
    if (g_sndMonoFold && strOk) {
        SndCall(&p[0], 0x40AB4A, 0xE9, hkSndMonoFold, 6, kMono);
        g_sndMonoOn = SndApplySet(p, 1, "Mono stream fold (0040AB4A)");
    }
    if (g_sndMonoFold && musOk) {
        SndCall(&p[0], 0x4115E8, 0xE8, hkSndLoadMusic, 5, kMusic);
        g_sndMusicOn = SndApplySet(p, 1, "Mono music fold (004115E8)");
    }
    {   // v3.56 SD356: Background: the four places the game makes a sound buffer (whole instructions checked, one byte written)
        SndPatch q[4];
        int ok = 1;
        for (i = 0; i < 4 && ok; ++i) {
            Site s;
            memset(&s, 0, sizeof s);
            s.va = kSndBgSites[i].va, s.len = kSndBgSites[i].len;
            memcpy(s.stock, kSndBgSites[i].stock, kSndBgSites[i].len);
            if (!SiteOk(&s)) {
                const BYTE *b = (const BYTE *)(ULONG_PTR)s.va;
                Log("sound: Background: %08lX is not the GOG v7 code (%02X %02X %02X %02X ...; another mod?; %s): not installed, the "
                    "game's own focus (muted while another window is in front)", s.va, b[0], b[1], b[2], b[3], kSndBgSites[i].what);
                ok = 0;
            }
        }
        if (ok) {
            for (i = 0; i < 4; ++i) {
                memset(&q[i], 0, sizeof q[i]);
                q[i].va = kSndBgSites[i].va + kSndBgSites[i].at, q[i].len = 1;
                q[i].stock[0] = kSndBgSites[i].stock[kSndBgSites[i].at];
                q[i].b[0] = SndBgByte(g_sndBg);
            }
            g_sndBgOn = SndApplySet(q, 4, "Background (004095FE / 00409B02 / 0040A14C / 0040A723)");
        }
        Log("sound: background: [Sound] Background %s (the buffer sites 004095FE / 00409B02 / 0040A14C / 0040A723 %s); keep-awake %s; "
            "device watch %s", kSndBgName[g_sndBg], g_sndBgOn ? "in" : "NOT IN: the game's own focus",
            g_sndKeepOn ? "on at the first frame" : "off ([Sound] KeepAwake=0)", g_sndDevWatch ? "on at the first frame" : "off ([Sound] DeviceWatch=0)");
    }
    SndTextsDynamic();
    Log("sound: in: pan law %s, volume hooks %s (Night Mode), Room Reverb %s, Mono fold %s (streams) / %s (music); "
        "the mode at the first frame (%s)",
        g_sndPanOn ? "Smooth (004090BD / 0040B617)" : g_sndLawStock ? "Stock ([Sound] PanLaw=Stock: not patched)" : "NOT IN (the game's own)",
        g_sndVolOn ? "in" : "NOT IN", g_sndRevOn ? "in (the sound reads of 00ED4F40)" : "NOT IN",
        g_sndMonoOn ? "in" : g_sndMonoFold ? "NOT IN" : "off (MonoFold=0)", g_sndMusicOn ? "in" : g_sndMonoFold ? "NOT IN" : "off",
        g_sndMigrate == 1 ? "first start: from the save's Sound" : g_sndMigrate == 2 ? "[Sound] Mode is not a mode: from the save's Sound"
                                                                                    : kSndModeName[SndModeNow()]);
}

// ---------------------------------------------------------------- the first frame: mode, probe, start line
typedef struct { WORD tag, ch; DWORD rate, bps; WORD align, bits, cb; } SndWfx;
typedef struct { DWORD size, flags, bytes, reserved; SndWfx *wfx; GUID alg; } SndDesc;  // DSBUFFERDESC (0x24)
typedef struct { DWORD size, flags; GUID cls; DWORD_PTR r1, r2; } SndFxDesc;             // DSEFFECTDESC (0x20)
static const GUID kSndHrtfFull = { 0xC2413340, 0x1C1B, 0x11D2, { 0x94, 0xF5, 0x00, 0xC0, 0x4F, 0xC2, 0x8A, 0xCA } };
static const GUID kSndFxReverb = { 0x87FC0268, 0x9A55, 0x4360, { 0x95, 0xAA, 0x00, 0x4A, 0x1D, 0x9D, 0xE2, 0x6C } };
static const GUID kSndIidBuf8 = { 0x6825A449, 0x7524, 0x4D82, { 0x92, 0x0F, 0x50, 0xE3, 0x6A, 0xB3, 0xAB, 0x1E } };
static const GUID kSndIidReverb = { 0x46858C3A, 0x0DC6, 0x45E3, { 0xB7, 0x60, 0xD4, 0xEE, 0xF1, 0x6C, 0xB3, 0x25 } };
typedef HRESULT(__stdcall *SndCreate_t)(void *, const SndDesc *, void **, void *);
typedef HRESULT(__stdcall *SndQi_t)(void *, const GUID *, void **);
typedef ULONG(__stdcall *SndRel_t)(void *);
typedef HRESULT(__stdcall *SndSetFx_t)(void *, DWORD, SndFxDesc *, DWORD *);
typedef HRESULT(__stdcall *SndGetObj_t)(void *, const GUID *, DWORD, const GUID *, void **);
typedef HRESULT(__stdcall *SndSpk_t)(void *, DWORD *);
// a buffer as the game's Play3D (or Play2D with fx) makes it, with the Waves Reverb: 1 = it works here
static int SndProbe(void *ds, int threeD, char *out, size_t n)
{
    SndWfx w = { 1, 1, 22050, 44100, 2, 16, 0 };
    SndDesc d;
    SndFxDesc fx;
    void *b = NULL, *b8 = NULL, *rv = NULL;
    DWORD res = 0;
    HRESULT hc, hf = E_FAIL, ho = E_FAIL;
    int ok = 0;
    memset(&d, 0, sizeof d);
    d.size = sizeof d;
    d.flags = (threeD ? 0x10 : 0x40) | 0x80 | 0x200;  // CTRL3D or CTRLPAN, CTRLVOLUME, CTRLFX
    d.bytes = 0x80000;
    d.wfx = &w;
    if (threeD) d.alg = kSndHrtfFull;
    hc = ((SndCreate_t)SND_VTC(ds, 3))(ds, &d, &b, NULL);
    if (SUCCEEDED(hc) && b && SUCCEEDED(((SndQi_t)SND_VTC(b, 0))(b, &kSndIidBuf8, &b8)) && b8) {
        memset(&fx, 0, sizeof fx);
        fx.size = sizeof fx;
        fx.cls = kSndFxReverb;
        hf = ((SndSetFx_t)SND_VTC(b8, 21))(b8, 1, &fx, &res);
        if (SUCCEEDED(hf) && (res & 3)) {
            ho = ((SndGetObj_t)SND_VTC(b8, 23))(b8, &kSndFxReverb, 0, &kSndIidReverb, &rv);
            ok = SUCCEEDED(ho) && rv != NULL;
        }
        if (rv) ((SndRel_t)SND_VTC(rv, 2))(rv);
    }
    if (b8) ((SndRel_t)SND_VTC(b8, 2))(b8);
    if (b) ((SndRel_t)SND_VTC(b, 2))(b);
    sprintf_s(out, n, "%s buffer hr %08lX%s, SetFX hr %08lX result %lu, reverb object hr %08lX", threeD ? "3D" : "2D",
              (unsigned long)hc, hc == 0x0878000A ? " (DS_NO_VIRTUALIZATION: no HRTF, plain 3D)" : "", (unsigned long)hf,
              (unsigned long)res, (unsigned long)ho);
    return ok;
}
// ---------------------------------------------------------------- v3.56 SD356: keep-awake, focus, the device watch
typedef HRESULT(__stdcall *SndLock_t)(void *, DWORD, DWORD, void **, DWORD *, void **, DWORD *, DWORD);
typedef HRESULT(__stdcall *SndUnlock_t)(void *, void *, DWORD, void *, DWORD);
typedef HRESULT(__stdcall *SndPlay_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(__stdcall *SndStatus_t)(void *, DWORD *);
typedef HRESULT(__stdcall *SndRestore_t)(void *);
// IDirectSoundBuffer: 2 Release, 9 GetStatus, 11 Lock, 12 Play, 19 Unlock, 20 Restore
static HRESULT SndKeepFill(void *b)
{
    void *p1 = NULL, *p2 = NULL;
    DWORD n1 = 0, n2 = 0;
    HRESULT h = ((SndLock_t)SND_VTC(b, 11))(b, 0, sizeof g_sndKeepPcm, &p1, &n1, &p2, &n2, 0);
    if (FAILED(h)) return h;
    if (p1) memcpy(p1, g_sndKeepPcm, n1 < sizeof g_sndKeepPcm ? n1 : sizeof g_sndKeepPcm);
    if (p2 && n1 < sizeof g_sndKeepPcm) memcpy(p2, (const BYTE *)g_sndKeepPcm + n1, n2 < sizeof g_sndKeepPcm - n1 ? n2 : sizeof g_sndKeepPcm - n1);
    return ((SndUnlock_t)SND_VTC(b, 19))(b, p1, n1, p2, n2);
}
static void SndKeepStart(void *ds)  // the first frame (the game thread): one looping GLOBALFOCUS buffer of Refined's
{
    SndWfx w = { 1, 1, SND_KA_RATE, SND_KA_RATE * 2, 2, 16, 0 };
    SndDesc d;
    void *b = NULL;
    HRESULT hc, hf = E_FAIL, hp = E_FAIL;
    const int db10 = SndKeepLevelDb10(g_sndKeepLevel);
    if (!g_sndKeepOn) return;
    if (!ds) {
        Log("sound: keep-awake: no sound device: none");
        return;
    }
    SndKeepAwakeFill(g_sndKeepPcm, SND_KA_SAMPLES, g_sndKeepLevel);
    memset(&d, 0, sizeof d);
    d.size = sizeof d;
    d.flags = SND_DSBCAPS_GLOBALFOCUS;  // no CTRLVOLUME: full volume; Night Mode and the pan law never see it
    d.bytes = sizeof g_sndKeepPcm;
    d.wfx = &w;
    __try {
        hc = ((SndCreate_t)SND_VTC(ds, 3))(ds, &d, &b, NULL);
        if (SUCCEEDED(hc) && b) {
            hf = SndKeepFill(b);
            if (SUCCEEDED(hf)) hp = ((SndPlay_t)SND_VTC(b, 12))(b, 0, 0, 1);  // DSBPLAY_LOOPING
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        hc = E_UNEXPECTED;
    }
    if (FAILED(hc) || !b || FAILED(hf) || FAILED(hp)) {
        if (b) __try { ((SndRel_t)SND_VTC(b, 2))(b); } __except (EXCEPTION_EXECUTE_HANDLER) { }
        LogAnomaly("sound", "keep-awake: DirectSound would not make or play its buffer (create hr %08lX, fill hr %08lX, play hr %08lX): "
                   "none this session (a wireless headset may still fall asleep behind other windows)", (unsigned long)hc,
                   (unsigned long)hf, (unsigned long)hp);
        return;
    }
    g_sndKeepBuf = b;
    g_sndKeepAt = GetTickCount();
    {   // v3.60 SD360: made again after each device change (sndfollow.inc): the long line once
        static int s_said;
        if (s_said++) {
            LogV("sound: keep-awake: on again on the new sound device");
            return;
        }
    }
    Log("sound: keep-awake: on: a 45 Hz tone at %d.%d dBFS (level %d of 32767, far below hearing) loops under the game's sound, also "
        "while another window is in front (DirectSound's global focus): the sound device never carries a silent stream, so a "
        "wireless headset stays awake", db10 / 10, (db10 < 0 ? -db10 : db10) % 10, g_sndKeepLevel);
}
static void SndKeepCheck(void)  // every 2 s (the frame end): played again when DirectSound lost or stopped it
{
    void *const b = g_sndKeepBuf;
    DWORD st = 0;
    HRESULT h, hr = S_OK, hf = S_OK, hp = S_OK;
    static LONG s_q;
    if (!b || g_sndKeepHeld || GetTickCount() - g_sndKeepAt < 2000) return;  // v3.58 SD358: not while Mute holds it stopped
    g_sndKeepAt = GetTickCount();
    h = ((SndStatus_t)SND_VTC(b, 9))(b, &st);
    if (FAILED(h)) {
        if (LogQuota(&s_q, 10)) Log("sound: keep-awake: GetStatus hr %08lX (the device may be gone)", (unsigned long)h);
        InterlockedExchange(&g_sdfDead, 1);  // v3.60 SD360: the follow makes DirectSound again (sndfollow.inc)
        return;
    }
    if ((st & 1) && !(st & 2)) return;  // DSBSTATUS_PLAYING, not BUFFERLOST
    if (st & 2) {
        hr = ((SndRestore_t)SND_VTC(b, 20))(b);
        if (SUCCEEDED(hr)) hf = SndKeepFill(b);
    }
    if (SUCCEEDED(hr) && SUCCEEDED(hf)) hp = ((SndPlay_t)SND_VTC(b, 12))(b, 0, 0, 1);
    if (FAILED(hr) || FAILED(hf) || FAILED(hp)) InterlockedExchange(&g_sdfDead, 1);  // v3.60 SD360: lost for good: the device is gone
    if (LogQuota(&s_q, 10))
        Log("sound: keep-awake: it had stopped (status %08lX%s): restore hr %08lX, fill hr %08lX, play hr %08lX", (unsigned long)st,
            st & 2 ? ", the buffer was lost" : "", (unsigned long)hr, (unsigned long)hf, (unsigned long)hp);
}
static void SndFocusTick(void)  // the frame end: each change of the game's window being in front, with what it does to the sound
{
    const DWORD now = GetTickCount();
    int f;
    static LONG s_q;
    if (now - g_sndFocusAt < 250) return;
    g_sndFocusAt = now;
    f = InFront() ? 1 : 0;
    if (g_sndFront < 0 || f == g_sndFront) {
        if (g_sndFront < 0) g_sndFront = f, g_sndFrontAt = now;
        return;
    }
    {
        const DWORD ms = now - g_sndFrontAt;
        g_sndFront = f, g_sndFrontAt = now;
        if (!LogQuota(&s_q, 40)) {
            if (s_q == 41) Log("sound: focus: 40 changes logged this session: the rest are not");
            return;
        }
        if (!f) {  // v3.58 SD358: Mute by the sound session, or (without one) v3.56's DirectSound focus rule
            const int sess = g_sndSessOn && g_sndSessOk && g_sdAlive;
            Log("sound: focus: another window is in front (the game was in front %lu.%lu s): Background %s: %s; keep-awake %s",
                ms / 1000, ms % 1000 / 100, kSndBgName[g_sndBg],
                !g_sndBg ? (sess ? "Refined mutes the game's sound session (every sound at once)" : "DirectSound mutes the game's sounds")
                : !g_sndBgOn ? "DirectSound mutes the game's sounds (no buffer sites this session)"
                : sess ? "the game's sounds go on" : "the game's sounds go on (those started since Background Play)",
                !g_sndKeepBuf ? "none" : !g_sndBg ? (sess ? "muted with it" : "stopped (Mute)") : "plays on (the device stays awake)");
        } else
            Log("sound: focus: the game is in front again after %lu.%lu s behind other windows: its sounds play%s", ms / 1000,
                ms % 1000 / 100, g_sndKeepBuf && !g_sndKeepHeld && g_sndBg ? " (the keep-awake signal kept the device awake)" : "");
    }
}
// v3.58 SD358: the keep-awake tone stopped / played again (Mute without a sound session, behind other windows)
static void SndKeepHoldSet(int hold)
{
    void *const b = g_sndKeepBuf;
    HRESULT h = E_FAIL;
    static LONG s_q;
    if (!b || hold == g_sndKeepHeld) return;
    g_sndKeepHeld = hold;
    __try {
        h = hold ? ((SndRestore_t)SND_VTC(b, 18))(b) : ((SndPlay_t)SND_VTC(b, 12))(b, 0, 0, 1);  // Stop (same shape as Restore) / Play(LOOPING)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        h = E_UNEXPECTED;
    }
    g_sndKeepAt = GetTickCount();
    if (LogQuota(&s_q, 20))
        Log("sound: keep-awake: %s (hr %08lX)", hold ? "stopped while another window is in front (Background Mute without a sound session)"
                                                     : "playing again", (unsigned long)h);
}
// v3.58 SD358: Mute without a sound session: how many of the game's buffers carry the global focus and play (they go on
// behind other windows until they end: made while the sites said Play). IDirectSoundBuffer 3 GetCaps, 9 GetStatus.
typedef HRESULT(__stdcall *SndCaps_t)(void *, DWORD *);
static int SndBgStale(void)
{
    int i, n = 0;
    for (i = 0; i < 64; ++i) {
        void *b;
        DWORD caps[5] = { sizeof caps, 0, 0, 0, 0 }, st = 0;  // DSBCAPS
        __try {
            b = i < 60 ? *(void *volatile *)(SND_PACK + 0x10F8 + 0x40 * i + 4)  // SndPack slot i's buffer
                       : *(void *volatile *)(ULONG_PTR)(0x6E8FE4 + 0x2D80D0 + 0x1AC0C8 * (i - 60));  // SndVoice channel's buffer
            if (b && !SdbIs(b) && SUCCEEDED(((SndCaps_t)SND_VTC(b, 3))(b, caps)) && (caps[1] & SND_DSBCAPS_GLOBALFOCUS) &&  // v3.59 SD359: not a stand-in
                SUCCEEDED(((SndStatus_t)SND_VTC(b, 9))(b, &st)) && (st & 1))
                ++n;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return -1;
        }
    }
    return n;
}

// The device watch: Windows' default render device (MMDevAPI), on a thread of its own (COM in the multithreaded apartment;
// ole32 loaded at run time: build.cmd links no COM library). IMMDeviceEnumerator: 4 GetDefaultAudioEndpoint, 5 GetDevice,
// 6 RegisterEndpointNotificationCallback; IMMDevice: 4 OpenPropertyStore, 5 GetId; IPropertyStore: 5 GetValue.
typedef struct { GUID fmtid; DWORD pid; } SdPropKey;
typedef struct { WORD vt, r1, r2, r3; union { WCHAR *pwsz; unsigned __int64 pad; } v; } SdPropVar;  // PROPVARIANT (16 on x86)
typedef HRESULT(WINAPI *SdCoInit_t)(void *, DWORD);
typedef HRESULT(WINAPI *SdCoCreate_t)(const GUID *, void *, DWORD, const GUID *, void **);
typedef void(WINAPI *SdCoFree_t)(void *);
typedef HRESULT(WINAPI *SdPvClear_t)(SdPropVar *);
typedef HRESULT(__stdcall *SdDefault_t)(void *, int, int, void **);
typedef HRESULT(__stdcall *SdGetDev_t)(void *, const WCHAR *, void **);
typedef HRESULT(__stdcall *SdRegister_t)(void *, void *);
typedef HRESULT(__stdcall *SdOpenProps_t)(void *, DWORD, void **);
typedef HRESULT(__stdcall *SdGetId_t)(void *, WCHAR **);
typedef HRESULT(__stdcall *SdGetValue_t)(void *, const SdPropKey *, SdPropVar *);
static const GUID kSdClsidEnum = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
static const GUID kSdIidEnum = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
static const GUID kSdIidNotify = { 0x7991EEC9, 0x7E89, 0x4D85, { 0x83, 0x90, 0x6C, 0x70, 0x3C, 0xEC, 0x60, 0xC0 } };
static const GUID kSdIidUnknown = { 0x00000000, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const SdPropKey kSdFriendlyName = { { 0xA45C254E, 0xDF1C, 0x4EFD, { 0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0 } }, 14 };
static SdCoFree_t g_sdCoFree;
static SdPvClear_t g_sdPvClear;
static CRITICAL_SECTION g_sdCs;
static HANDLE g_sdEvt;
static WCHAR g_sdGameId[256];       // the device the game plays on (set before the callback is registered; empty = none)
static WCHAR g_sdNewId[256];        // the latest default (g_sdCs)
static volatile LONG g_sdNewDefault, g_sdGameState = -1;  // a default change to look at; the game device's new state (-1 none)
// IMMNotificationClient (one static object: AddRef / Release count nothing). These run on MMDevAPI's threads: they only
// copy and signal; the watch thread looks names up and logs.
typedef struct { const void *const *vtbl; } SdNotify;
static HRESULT __stdcall SdnQi(SdNotify *s, const GUID *iid, void **out)
{
    if (!out) return E_POINTER;
    if (iid && (!memcmp(iid, &kSdIidUnknown, sizeof(GUID)) || !memcmp(iid, &kSdIidNotify, sizeof(GUID)))) {
        *out = s;
        return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}
static ULONG __stdcall SdnAddRef(SdNotify *s) { (void)s; return 2; }
static ULONG __stdcall SdnRelease(SdNotify *s) { (void)s; return 1; }
static int SdnIsGame(const WCHAR *id)  // v3.60 SD360: under g_sdCs (the game thread moves the game's device)
{
    int r;
    EnterCriticalSection(&g_sdCs);
    r = id && g_sdGameId[0] && !_wcsicmp(id, g_sdGameId);
    LeaveCriticalSection(&g_sdCs);
    return r;
}
static void SdnNoteAt(void)  // v3.61 SD361: the first notification's tick (the follow's time to the sound back counts from it)
{
    InterlockedCompareExchange(&g_sdfNoteAt, (LONG)(GetTickCount() | 1), 0);
}
static HRESULT __stdcall SdnState(SdNotify *s, const WCHAR *id, DWORD st)
{
    (void)s;
    SdnNoteAt();  // v3.61 SD361
    if (SdnIsGame(id)) {
        InterlockedExchange(&g_sdGameState, (LONG)st);
        if (st != 1) InterlockedExchange(&g_sdfDead, 1);  // v3.60 SD360: not active: DirectSound on it is dead from now on
    }
    InterlockedExchange(&g_sdvDirty, 1);  // v3.60 SD360: any device: the list again
    SetEvent(g_sdEvt);
    return S_OK;
}
static HRESULT __stdcall SdnAdded(SdNotify *s, const WCHAR *id)  // v3.60 SD360: the list again
{
    (void)s, (void)id;
    SdnNoteAt();  // v3.61 SD361
    InterlockedExchange(&g_sdvDirty, 1);
    SetEvent(g_sdEvt);
    return S_OK;
}
static HRESULT __stdcall SdnRemoved(SdNotify *s, const WCHAR *id)  // v3.60 SD360: the list again (the game's: dead)
{
    (void)s;
    SdnNoteAt();  // v3.61 SD361
    if (SdnIsGame(id)) InterlockedExchange(&g_sdfDead, 1);
    InterlockedExchange(&g_sdvDirty, 1);
    SetEvent(g_sdEvt);
    return S_OK;
}
static HRESULT __stdcall SdnDefault(SdNotify *s, int flow, int role, const WCHAR *id)
{
    (void)s;
    if (flow != 0 || role != 0) return S_OK;  // eRender, eConsole (DirectSound's default device)
    SdnNoteAt();  // v3.61 SD361
    EnterCriticalSection(&g_sdCs);
    if (id) wcsncpy_s(g_sdNewId, sizeof g_sdNewId / sizeof g_sdNewId[0], id, _TRUNCATE);
    else g_sdNewId[0] = 0;
    LeaveCriticalSection(&g_sdCs);
    InterlockedExchange(&g_sdNewDefault, 1);
    InterlockedExchange(&g_sdvDirty, 1);  // v3.60 SD360: the list's default
    SetEvent(g_sdEvt);
    return S_OK;
}
static HRESULT __stdcall SdnProp(SdNotify *s, const WCHAR *id, SdPropKey key) { (void)s, (void)id, (void)key; return S_OK; }
static const void *const kSdnVtbl[8] = { (const void *)SdnQi, (const void *)SdnAddRef, (const void *)SdnRelease, (const void *)SdnState,
                                         (const void *)SdnAdded, (const void *)SdnRemoved, (const void *)SdnDefault, (const void *)SdnProp };
static SdNotify g_sdNotify = { kSdnVtbl };
static void SdName(void *en, const WCHAR *id, char *out, int n)  // a device's friendly name (ASCII), "?" when it has none
{
    void *dev = NULL, *ps = NULL;
    SdPropVar pv;
    strcpy_s(out, n, "?");
    if (!id || !id[0]) {
        strcpy_s(out, n, "no device");
        return;
    }
    memset(&pv, 0, sizeof pv);
    if (SUCCEEDED(((SdGetDev_t)SND_VTC(en, 5))(en, id, &dev)) && dev) {
        if (SUCCEEDED(((SdOpenProps_t)SND_VTC(dev, 4))(dev, 0 /*STGM_READ*/, &ps)) && ps) {
            if (SUCCEEDED(((SdGetValue_t)SND_VTC(ps, 5))(ps, &kSdFriendlyName, &pv)) && pv.vt == 31 /*VT_LPWSTR*/ && pv.v.pwsz)
                SndDevNameAscii((const unsigned short *)pv.v.pwsz, out, n);
            if (g_sdPvClear) g_sdPvClear(&pv);
            ((SndRel_t)SND_VTC(ps, 2))(ps);
        }
        ((SndRel_t)SND_VTC(dev, 2))(dev);
    }
}
// v3.58 SD358: the game's audio sessions (WASAPI, under DirectSound and DirectShow), on the watch thread (COM, MTA).
// IMMDeviceEnumerator 3 EnumAudioEndpoints, 5 GetDevice; IMMDeviceCollection 3 GetCount, 4 Item; IMMDevice 3 Activate;
// IAudioSessionManager 4 GetSimpleAudioVolume; IAudioSessionManager2 5 GetSessionEnumerator; IAudioSessionEnumerator
// 3 GetCount, 4 GetSession; IAudioSessionControl 3 GetState (2 = expired); IAudioSessionControl2 14 GetProcessId;
// ISimpleAudioVolume 5 SetMute, 6 GetMute (Windows SDK 10.0.26100: audiopolicy.h, audioclient.h, mmdeviceapi.h).
static const GUID kSdIidSessMgr2 = { 0x77AA99A0, 0x1BD6, 0x484F, { 0x8B, 0xC7, 0x2C, 0x65, 0x4C, 0x9A, 0x9B, 0x6F } };
static const GUID kSdIidSessCtl2 = { 0xBFB7FF88, 0x7239, 0x4FC9, { 0x8F, 0xA2, 0x07, 0xC9, 0x50, 0xBE, 0x9C, 0x6D } };
static const GUID kSdIidSimpleVol = { 0x87CE5498, 0x68D6, 0x44E5, { 0x92, 0x15, 0x6D, 0xA4, 0x7E, 0xF8, 0x83, 0xD8 } };
typedef HRESULT(__stdcall *SdEnumEp_t)(void *, int, DWORD, void **);
typedef HRESULT(__stdcall *SdCount_t)(void *, UINT *);
typedef HRESULT(__stdcall *SdItem_t)(void *, UINT, void **);
typedef HRESULT(__stdcall *SdActivate_t)(void *, const GUID *, DWORD, void *, void **);
typedef HRESULT(__stdcall *SdGetSimple_t)(void *, const GUID *, DWORD, void **);
typedef HRESULT(__stdcall *SdGetEnum_t)(void *, void **);
typedef HRESULT(__stdcall *SdGetState_t)(void *, int *);
typedef HRESULT(__stdcall *SdGetPid_t)(void *, DWORD *);
typedef HRESULT(__stdcall *SdSetMute_t)(void *, BOOL, const GUID *);
typedef HRESULT(__stdcall *SdGetMute_t)(void *, BOOL *);
#include "sndfollow.inc"  // v3.60 SD360: the sound follows the device; Sound > Audio Device (after the watch's helpers, before its thread)
#include "sndmute_sim.h"  // v3.61 SD361: Background Mute follows the device (the watch thread's passes, the front / retry rules)
#define SD_MUTED_MAX 16
#define SD_ID_MAX 640  // a session identifier: "{endpoint id}|\Device\...\SILENT HILL 4.exe%b{GUID}" (UTF-16)
// v3.58 SD358-001 (Codex): Refined's mutes are told apart by the session's identity (sound_sim.h). IAudioSessionControl
// 10 RegisterAudioSessionNotification, 11 UnregisterAudioSessionNotification; IAudioSessionControl2 12 GetSessionIdentifier;
// IAudioSessionManager 3 GetAudioSessionControl; IAudioSessionEvents {24918ACC-64B3-37C1-8CA9-74A66E9957A8} 3 .. 9.
static const GUID kSdIidSessEvents = { 0x24918ACC, 0x64B3, 0x37C1, { 0x8C, 0xA9, 0x74, 0xA6, 0x6E, 0x99, 0x57, 0xA8 } };
static const GUID kSdCtx = { 0x5D3E8A41, 0x7C2B, 0x4F9E, { 0x9A, 0x61, 0x53, 0x48, 0x34, 0x52, 0xA3, 0x58 } };  // Refined's SetMute
typedef HRESULT(__stdcall *SdGetCtl_t)(void *, const GUID *, DWORD, void **);
typedef HRESULT(__stdcall *SdGetIdent_t)(void *, WCHAR **);
typedef HRESULT(__stdcall *SdRegEv_t)(void *, void *);
typedef struct { const void *const *vtbl; int idx; } SdEvt;  // IAudioSessionEvents, one static object per held slot
typedef struct {
    void *sav, *ctl;          // ISimpleAudioVolume, IAudioSessionControl (held; the watch thread only)
    int reg;                  // the events callback is registered
    unsigned long t;          // when Refined muted it (seconds since 1970)
    volatile LONG touched, lastMute;  // SND_TOUCH_*: someone else changed it (the callback, MMDevAPI's thread)
    int conf;                 // v3.58 SD358-003: its SetMute worked (the marker's entry "muted"; 0 = "pending")
    WCHAR id[SD_ID_MAX];
} SdHeld;
static SdHeld g_sdHeld[SD_MUTED_MAX];
static SdEvt g_sdEvtObj[SD_MUTED_MAX];
static int g_sdMutedN;
static volatile LONG g_sdTouchSeq;  // bumped by the callback; the watch thread rewrites the marker and logs
typedef struct { WCHAR id[SD_ID_MAX]; unsigned long t; int used, st; } SdMark;  // v3.58 SD358-003: + st (SND_MARK_*)
static SdMark g_sdKeep[SD_MUTED_MAX];  // marker entries kept for a later start (not found now / could not be unmuted)
static int g_sdKeepN;
static int g_sdMarkDirty;  // v3.58 SD358-003: the last marker write failed: written again at the watch thread's next pass
typedef struct {
    int act, left, failed, full, noid, noreg, nomark, pend; HRESULT hr; SdMark *marks; int nmarks;  // v3.58 SD358-002: + nomark  // v3.58 SD358-003: + pend
    int named, others, user, all, behind;     // v3.61 SD361: the front / retry passes: Refined's own unmuted, the others unmuted,
    const WCHAR (*userIds)[SD_ID_MAX]; int nuser;  // the user's mixer mutes left; FrontUnmuteAll; behind; the ids the user muted again
} SdSweep;
enum { SD_SW_COUNT, SD_SW_MUTE, SD_SW_START, SD_SW_FRONT, SD_SW_RETRY };  // v3.61 SD361: + FRONT (in front again), RETRY (after a device change, the exit)
static HRESULT __stdcall SdeQi(SdEvt *s, const GUID *iid, void **out)
{
    if (!out) return E_POINTER;
    if (iid && (!memcmp(iid, &kSdIidUnknown, sizeof(GUID)) || !memcmp(iid, &kSdIidSessEvents, sizeof(GUID)))) {
        *out = s;
        return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}
static ULONG __stdcall SdeAddRef(SdEvt *s) { (void)s; return 2; }
static ULONG __stdcall SdeRelease(SdEvt *s) { (void)s; return 1; }
static HRESULT __stdcall SdeStr(SdEvt *s, const WCHAR *a, const GUID *c) { (void)s, (void)a, (void)c; return S_OK; }
static HRESULT __stdcall SdeVol(SdEvt *s, float vol, BOOL mute, const GUID *ctx)  // OnSimpleVolumeChanged
{
    SdHeld *const h = &g_sdHeld[(unsigned)s->idx < SD_MUTED_MAX ? s->idx : 0];
    int lm = (int)h->lastMute, t;
    (void)vol;
    if (ctx && !memcmp(ctx, &kSdCtx, sizeof(GUID))) return S_OK;  // Refined's own SetMute
    t = SndSessTouchStep((int)h->touched, &lm, mute != 0);
    InterlockedExchange(&h->lastMute, lm);
    if (t != (int)h->touched) {
        InterlockedExchange(&h->touched, t);
        InterlockedIncrement(&g_sdTouchSeq);
        if (g_sdEvt) SetEvent(g_sdEvt);
    }
    return S_OK;
}
static HRESULT __stdcall SdeChan(SdEvt *s, DWORD n, float *v, DWORD ch, const GUID *c) { (void)s, (void)n, (void)v, (void)ch, (void)c; return S_OK; }
static HRESULT __stdcall SdeGroup(SdEvt *s, const GUID *g, const GUID *c) { (void)s, (void)g, (void)c; return S_OK; }
static HRESULT __stdcall SdeState(SdEvt *s, int st) { (void)s, (void)st; return S_OK; }
static HRESULT __stdcall SdeDisc(SdEvt *s, int r) { (void)s, (void)r; return S_OK; }
static const void *const kSdeVtbl[10] = { (const void *)SdeQi, (const void *)SdeAddRef, (const void *)SdeRelease, (const void *)SdeStr,
                                          (const void *)SdeStr, (const void *)SdeVol, (const void *)SdeChan, (const void *)SdeGroup,
                                          (const void *)SdeState, (const void *)SdeDisc };
static unsigned long SdNow(void)  // seconds since 1970
{
    FILETIME ft;
    ULARGE_INTEGER u;
    GetSystemTimeAsFileTime(&ft);
    u.LowPart = ft.dwLowDateTime, u.HighPart = ft.dwHighDateTime;
    return (unsigned long)((u.QuadPart - 116444736000000000ull) / 10000000ull);
}
// a session's identifier (NULL / empty: none readable)
static void SdSessIdent(void *ctl2, WCHAR *out)
{
    WCHAR *id = NULL;
    out[0] = 0;
    if (ctl2 && g_sdCoFree && SUCCEEDED(((SdGetIdent_t)SND_VTC(ctl2, 12))(ctl2, &id)) && id) {
        if (wcslen(id) < SD_ID_MAX) wcscpy_s(out, SD_ID_MAX, id);  // a longer one counts as none (never cut: it must match whole)
        g_sdCoFree(id);
    }
}
static int SdHeldFind(const WCHAR *id)
{
    int k;
    for (k = 0; id[0] && k < g_sdMutedN; ++k)
        if (!_wcsicmp(g_sdHeld[k].id, id)) return k;
    return -1;
}
static int SdMarkFind(SdMark *m, int n, const WCHAR *id)
{
    int k;
    for (k = 0; id[0] && k < n; ++k)
        if (!_wcsicmp(m[k].id, id)) return k;
    return -1;
}
// v3.61 SD361: g_sdKeep's entries are the unmutes still to do (Refined's confirmed mutes: an unmute that failed, an SH4Refined.muted
// entry not found at the start). They are tried again after each device change, in front again and at the exit (sndmute_sim.h).
static int SdKeepFind(const WCHAR *id)  // an entry still to do for this session identity, -1 = none
{
    int k;
    for (k = 0; id[0] && k < g_sdKeepN; ++k)
        if (!g_sdKeep[k].used && SndMarkMayUnmute(g_sdKeep[k].st) && !_wcsicmp(g_sdKeep[k].id, id)) return k;
    return -1;
}
static void SdKeepCount(void)  // g_sdRetryN for the game thread (SndBgExit)
{
    int k, n = 0;
    for (k = 0; k < g_sdKeepN; ++k) n += !g_sdKeep[k].used && SndMarkMayUnmute(g_sdKeep[k].st);
    InterlockedExchange(&g_sdRetryN, n);
}
static void SdKeepAdd(const WCHAR *id, unsigned long t, int st)  // an unmute that failed: still named (once per identity)
{
    int k;
    for (k = 0; k < g_sdKeepN; ++k)
        if (!_wcsicmp(g_sdKeep[k].id, id)) {
            g_sdKeep[k].used = 0;
            if (st == SND_MARK_MUTED) g_sdKeep[k].st = st;
            return;
        }
    if (g_sdKeepN >= SD_MUTED_MAX) return;
    wcscpy_s(g_sdKeep[g_sdKeepN].id, SD_ID_MAX, id);
    g_sdKeep[g_sdKeepN].t = t, g_sdKeep[g_sdKeepN].used = 0, g_sdKeep[g_sdKeepN].st = st;
    ++g_sdKeepN;
}
static int SdKeepCompact(void)  // the entries done (used) dropped; how many
{
    int k, j = 0, n = 0;
    for (k = 0; k < g_sdKeepN; ++k)
        if (g_sdKeep[k].used) ++n;
        else if (j != k) g_sdKeep[j++] = g_sdKeep[k];
        else ++j;
    g_sdKeepN = j;
    SdKeepCount();
    return n;
}
// The file SH4Refined.muted (next to SH4Refined.ini) names every session Refined holds muted (and the entries kept for a later
// start); it is written before each mute and removed when nothing is named. Windows keeps a session's mute across starts: the
// next start unmutes exactly the sessions named there that are still muted. A file of its own, not an ini key (the ini is not
// rewritten at every Alt+Tab, never from this thread).
static void SdMarkerPath(char *out, size_t n) { OwnMutedPath(out, n); }  // v3.66 PK366: SH4Refined\ (ownfolder.inc; was the game folder)  // v3.76 L1: the WRITE place (data\SH4Refined.muted); SdMarkerRead reads where it is (OwnMutedReadPath)
// v3.58 SD358-002 (Codex): every write is checked whole (sound_sim.h SndMarkWriteOk); 1 = all of it went out
static int SdWriteAll(HANDLE f, const void *p, DWORD n)
{
    DWORD w = 0;
    const BOOL ok = WriteFile(f, p, n, &w, NULL);
    return SndMarkWriteOk(n, w, ok != 0);
}
static int SdMarkLine(HANDLE f, unsigned long t, int st, const WCHAR *id)  // 0 = the entry could not be written (or not made)
{   // v3.58 SD358-003: "<time>\t<muted | pending>\t<identifier>" (sound_sim.h SndMarkParse)
    char line[SD_ID_MAX * 3 + 32];
    int n = sprintf_s(line, sizeof line, "%lu\t%s\t", t, SndMarkWord(st)), u;
    u = WideCharToMultiByte(CP_UTF8, 0, id, -1, line + n, (int)sizeof line - n - 3, NULL, NULL);
    if (u <= 1) return 0;
    n += u - 1;
    line[n++] = '\r', line[n++] = '\n';
    return SdWriteAll(f, line, (DWORD)n);
}
// v3.58 SD358-002 (Codex): transactional. The marker is written to SH4Refined.muted.tmp, every write whole, flushed, closed,
// then moved over SH4Refined.muted (MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); nothing named = the marker removed.
// 1 = SH4Refined.muted now names exactly the held, untouched sessions and the kept entries. 0 = it could not: the temporary
// file is removed, the old marker stays as it was (sound_sim.h SndMarkCommit), and the caller does not mute a session the new
// marker would have named (a mute that could not be recognised after a forced exit is never made).
// v3.58 SD358-003 (Codex): each entry carries its state (sound_sim.h SndMarkParse): a held session is "pending" until its SetMute
// worked, then "muted"; only "muted" unmutes at the next start. A failed write sets g_sdMarkDirty (SndMarkDirty): the watch
// thread writes the marker again at its next pass (the only thread that writes it); a whole write clears it.
static int SdMarkerWriteNow(void)
{
    static const char kText[] = "# SH4 Refined muted these sound sessions of the game while another window was in front. If this file is "
                                "still here, the game ended before it could unmute them: the next start unmutes the ones named here as "
                                "\"muted\" that are still muted (a \"pending\" one, a mute not confirmed, is left as it is). Safe to "
                                "delete.\r\n";  // v3.58 SD358-003: + the states
    char path[MAX_PATH + 32], tmp[MAX_PATH + 40];
    int k, n = 0, opened, ok, flushed = 0, closed = 0, replaced = 0;
    DWORD err = 0;
    HANDLE f;
    static LONG s_q;
    for (k = 0; k < g_sdMutedN; ++k) n += SndMarkKeep((int)g_sdHeld[k].touched);
    SdMarkerPath(path, sizeof path);
    if (!n && !g_sdKeepN) {
        if (DeleteFileA(path) || GetLastError() == ERROR_FILE_NOT_FOUND) { OwnMutedOldDrop(); return 1; }  // v3.76 L1: the old copies it replaces go too
        if (LogQuota(&s_q, 3)) Log("sound: background: %s could not be deleted (error %lu)", path, GetLastError());
        return 0;
    }
    sprintf_s(tmp, sizeof tmp, "%s.tmp", path);
    f = CreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    opened = f != INVALID_HANDLE_VALUE;
    ok = opened && SdWriteAll(f, kText, sizeof kText - 1);
    for (k = 0; ok && k < g_sdMutedN; ++k)
        if (SndMarkKeep((int)g_sdHeld[k].touched)) ok = SdMarkLine(f, g_sdHeld[k].t, SndMarkHeldState(g_sdHeld[k].conf), g_sdHeld[k].id);
    for (k = 0; ok && k < g_sdKeepN; ++k) ok = SdMarkLine(f, g_sdKeep[k].t, g_sdKeep[k].st, g_sdKeep[k].id);
    if (ok) flushed = FlushFileBuffers(f) != 0;
    if (!flushed) err = GetLastError();
    if (opened) {
        closed = CloseHandle(f) != 0;
        if (flushed && closed) {
            replaced = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
            if (!replaced) err = GetLastError();
        }
    } else {
        err = GetLastError();
    }
    if (SndMarkCommit(opened, ok, flushed, closed, replaced)) { OwnMutedOldDrop(); return 1; }  // v3.76 L1: the new marker names everything still to do: no stale old one
    if (opened) DeleteFileA(tmp);  // the old SH4Refined.muted is untouched
    if (LogQuota(&s_q, 3))
        Log("sound: background: SH4Refined.muted could not be written (%s failed, error %lu): the old one is kept; a sound session it "
            "would newly name is not muted (Background Mute by DirectSound's own focus rule for it)", !opened ? "create" : !ok ? "a write"
            : !flushed ? "the flush" : !closed ? "the close" : "the replace", (unsigned long)err);
    return 0;
}
static int SdMarkerWrite(void)  // v3.58 SD358-003: every write through here; a failure is written again at the next pass
{
    const int r = SdMarkerWriteNow();
    g_sdMarkDirty = SndMarkDirty(r);
    return r;
}
// the marker's entries at the start (expired ones dropped: *dropped)
static int SdMarkerRead(SdMark *m, int max, int *dropped)
{
    char path[MAX_PATH + 32], *buf, *p;
    HANDLE f;
    DWORD size, got = 0;
    int n = 0;
    const unsigned long now = SdNow();
    *dropped = 0;
    OwnMutedReadPath(path, sizeof path);  // v3.76 L1: data\, then SH4Refined\, then the game folder's (where it is); the next write goes to data\ (new place)
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return -1;
    size = GetFileSize(f, NULL);
    buf = size != INVALID_FILE_SIZE && size < 256 * 1024 ? (char *)HeapAlloc(GetProcessHeap(), 0, size + 1) : NULL;
    if (buf && ReadFile(f, buf, size, &got, NULL)) {
        buf[got] = 0;
        for (p = buf; *p && n < max;) {
            unsigned long t;
            const char *id;
            size_t len;
            int st;
            char *e = strchr(p, '\n');
            if (SndMarkParse(p, &t, &st, &id, &len)) {  // v3.58 SD358-003: + the state
                if (SndMarkExpired(now, t)) ++*dropped;
                else {
                    const int wn = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, id, (int)len, m[n].id, SD_ID_MAX - 1);
                    if (wn > 0) {  // (too long or not UTF-8: 0, the line is skipped)
                        m[n].id[wn] = 0;
                        m[n].t = t, m[n].used = 0, m[n].st = st;
                        ++n;
                    }
                }
            }
            if (!e) break;
            p = e + 1;
        }
    }
    if (buf) HeapFree(GetProcessHeap(), 0, buf);
    CloseHandle(f);
    return n;
}
static void SdHeldDrop(int k)  // unregister the callback, release the references
{
    SdHeld *const h = &g_sdHeld[k];
    if (h->reg && h->ctl) ((SdRegEv_t)SND_VTC(h->ctl, 11))(h->ctl, &g_sdEvtObj[k]);
    if (h->ctl) ((SndRel_t)SND_VTC(h->ctl, 2))(h->ctl);
    if (h->sav) ((SndRel_t)SND_VTC(h->sav, 2))(h->sav);
    h->ctl = h->sav = NULL, h->reg = 0;
}
// one session of the game's process: what the sweep does with it (sound_sim.h's rules); 1 = its references are kept
static int SdSessOne(void *sav, void *ctl, const WCHAR *id, SdSweep *w, int kind)
{
    BOOL m = FALSE;
    HRESULT h = ((SdGetMute_t)SND_VTC(sav, 6))(sav, &m);
    int k;
    if (FAILED(h)) {
        ++w->failed, w->hr = h;
        return 0;
    }
    if (kind == SD_SW_COUNT) return 0;
    if (kind == SD_SW_FRONT || kind == SD_SW_RETRY) {  // v3.61 SD361: in front again / after a device change (sndmute_sim.h)
        const int nk = SdKeepFind(id);
        int user = 0, act;
        for (k = 0; kind == SD_SW_FRONT && id[0] && k < w->nuser; ++k)
            if (!_wcsicmp(w->userIds[k], id)) user = 1;
        act = kind == SD_SW_FRONT ? SdmFrontAct(m != 0, nk >= 0, w->all, user) : SdmRetryAct(m != 0, nk >= 0, w->behind);
        if (nk >= 0 && !m) g_sdKeep[nk].used = 1;  // found and not muted (Windows kept no mute for it): nothing left to undo
        if (!act) {
            if (m && user) ++w->user;
            else if (m) ++w->left;
            return 0;
        }
        h = ((SdSetMute_t)SND_VTC(sav, 5))(sav, FALSE, &kSdCtx);
        if (FAILED(h)) {
            ++w->failed, w->hr = h;
            return 0;
        }
        ++w->act;
        if (nk >= 0) g_sdKeep[nk].used = 1, ++w->named;  // done: SdKeepCompact drops it from SH4Refined.muted
        else ++w->others;
        return 0;
    }
    if (kind == SD_SW_START) {
        static WCHAR seen[SD_MUTED_MAX * 2][SD_ID_MAX];  // the default session is also found by the enumeration: once
        static int nseen;
        if (id[0]) {
            for (k = 0; k < nseen; ++k)
                if (!_wcsicmp(seen[k], id)) return 0;
            if (nseen < SD_MUTED_MAX * 2) wcscpy_s(seen[nseen++], SD_ID_MAX, id);
        }
        k = SdMarkFind(w->marks, w->nmarks, id);
        if (k >= 0) w->marks[k].used = 1;
        if (!SndSessStartAct(m != 0, k >= 0 && SndMarkMayUnmute(w->marks[k].st))) {  // v3.58 SD358-003: a confirmed entry only
            if (m && k >= 0) ++w->pend;  // v3.58 SD358-003: named "pending" (a mute not confirmed): left as it is, logged once
            else if (m) ++w->left;  // muted, not named: the user's (or no identity): the game is muted in the Volume Mixer
            return 0;
        }
        h = ((SdSetMute_t)SND_VTC(sav, 5))(sav, FALSE, &kSdCtx);
        if (FAILED(h)) {
            ++w->failed, w->hr = h;
            w->marks[k].used = 0;  // kept: a later start tries again
        } else {
            ++w->act;
        }
        return 0;
    }
    if (!SndSessMuteAct(m != 0, SdHeldFind(id) >= 0)) {  // held already (this time behind), or muted by someone else: left
        ++w->left;
        return 0;
    }
    if (!id[0]) {  // no identity: a mute Refined could not recognise after an exit would stay: not muted
        ++w->noid;
        return 0;
    }
    if (g_sdMutedN >= SD_MUTED_MAX) {
        ++w->full;
        return 0;
    }
    k = g_sdMutedN++;
    memset(&g_sdHeld[k], 0, sizeof g_sdHeld[k]);
    wcscpy_s(g_sdHeld[k].id, SD_ID_MAX, id);
    g_sdHeld[k].t = SdNow();
    g_sdHeld[k].lastMute = 1;
    g_sdHeld[k].conf = 0;  // v3.58 SD358-003: named "pending" first (it never unmutes at a start)
    if (!SndSessMayMute(SdMarkerWrite())) {  // v3.58 SD358-002: named durably before the mute, or not muted at all
        --g_sdMutedN;
        ++w->nomark;
        return 0;
    }
    g_sdEvtObj[k].vtbl = kSdeVtbl, g_sdEvtObj[k].idx = k;
    ((SndRel_t)SND_VTC(ctl, 1))(ctl);  // AddRef: held
    g_sdHeld[k].ctl = ctl;
    g_sdHeld[k].reg = SUCCEEDED(((SdRegEv_t)SND_VTC(ctl, 10))(ctl, &g_sdEvtObj[k]));
    if (!g_sdHeld[k].reg) ++w->noreg;
    h = ((SdSetMute_t)SND_VTC(sav, 5))(sav, TRUE, &kSdCtx);
    if (FAILED(h)) {
        ++w->failed, w->hr = h;
        SdHeldDrop(k);
        --g_sdMutedN;
        SdMarkerWrite();  // v3.58 SD358-003: a failure keeps its "pending" entry (written again at the next pass): harmless, a
        return 0;         // pending entry never unmutes (a mute the user makes on it later stays theirs)
    }
    g_sdHeld[k].sav = sav;
    g_sdHeld[k].conf = 1;  // v3.58 SD358-003: confirmed: rewritten as "muted". If this write fails, g_sdMarkDirty: the watch
    SdMarkerWrite();       // thread writes it again at each pass (the 2 s re-sweep while behind). If every write fails until a
    ++w->act;              // forced exit, the entry stays "pending": the next start leaves the session muted and its log line
    return 1;              // says to unmute the game in the Windows Volume Mixer (README, known limits)
}
// every session of this process on every active output device (the game's DirectSound plays on one of them; a film's
// DirectShow sound may play on another): how many were found (-1 = no device list); *devs = the devices looked at
static int SdSweepAll(void *en, SdSweep *w, int kind, int *devs)
{
    void *coll = NULL;
    UINT nd = 0, d;
    int found = 0;
    const DWORD pid = GetCurrentProcessId();
    static WCHAR id[SD_ID_MAX];  // the watch thread only
    *devs = 0;
    if (FAILED(((SdEnumEp_t)SND_VTC(en, 3))(en, 0 /*eRender*/, 1 /*DEVICE_STATE_ACTIVE*/, &coll)) || !coll) return -1;
    if (FAILED(((SdCount_t)SND_VTC(coll, 3))(coll, &nd))) nd = 0;
    for (d = 0; d < nd && d < 32; ++d) {
        void *dev = NULL, *mgr = NULL, *se = NULL;
        UINT ns = 0, i;
        if (FAILED(((SdItem_t)SND_VTC(coll, 4))(coll, d, &dev)) || !dev) continue;
        if (SUCCEEDED(((SdActivate_t)SND_VTC(dev, 3))(dev, &kSdIidSessMgr2, 0x17 /*CLSCTX_ALL*/, NULL, &mgr)) && mgr) {
            ++*devs;
            if (SUCCEEDED(((SdGetEnum_t)SND_VTC(mgr, 5))(mgr, &se)) && se) {
                if (FAILED(((SdCount_t)SND_VTC(se, 3))(se, &ns))) ns = 0;
                for (i = 0; i < ns && i < 256; ++i) {
                    void *ctl = NULL, *ctl2 = NULL, *sav = NULL;
                    DWORD p = 0;
                    int st = 2;
                    if (FAILED(((SdItem_t)SND_VTC(se, 4))(se, i, &ctl)) || !ctl) continue;
                    if (SUCCEEDED(((SndQi_t)SND_VTC(ctl, 0))(ctl, &kSdIidSessCtl2, &ctl2)) && ctl2 &&
                        ((SdGetPid_t)SND_VTC(ctl2, 14))(ctl2, &p) == S_OK && p == pid &&  // S_OK: one process (not a shared session)
                        SUCCEEDED(((SdGetState_t)SND_VTC(ctl, 3))(ctl, &st)) && st != 2 &&
                        SUCCEEDED(((SndQi_t)SND_VTC(ctl, 0))(ctl, &kSdIidSimpleVol, &sav)) && sav) {
                        ++found;
                        SdSessIdent(ctl2, id);
                        if (SdSessOne(sav, ctl, id, w, kind)) sav = NULL;  // kept in g_sdHeld (ctl AddRef'd there)
                    }
                    if (sav) ((SndRel_t)SND_VTC(sav, 2))(sav);
                    if (ctl2) ((SndRel_t)SND_VTC(ctl2, 2))(ctl2);
                    ((SndRel_t)SND_VTC(ctl, 2))(ctl);
                }
                ((SndRel_t)SND_VTC(se, 2))(se);
            }
            ((SndRel_t)SND_VTC(mgr, 2))(mgr);
        }
        ((SndRel_t)SND_VTC(dev, 2))(dev);
    }
    ((SndRel_t)SND_VTC(coll, 2))(coll);
    return found;
}
// the thread's start: the sessions SH4Refined.muted names and that are still muted are unmuted (Refined's own mutes, left by a
// game that ended behind other windows); a muted session it does not name is left (the user's) and logged; the game's
// sessions are counted
static void SdSessStart(void *en, int haveDs, const char *game)
{
    static SdMark marks[SD_MUTED_MAX * 2];
    SdSweep w;
    int devs = 0, n, k, dropped = 0, kept = 0, had, pend = 0, absent = 0;  // v3.58 SD358-003: + pend  // v3.60 SD360: + absent
    memset(&w, 0, sizeof w);
    w.nmarks = SdMarkerRead(marks, SD_MUTED_MAX * 2, &dropped);
    w.marks = marks;
    had = w.nmarks >= 0;  // the file is there (even with no entry: v3.58 SD358's first one-line form): rewritten or removed
    if (w.nmarks < 0) w.nmarks = 0;
    if (g_sdGameId[0]) {  // the default session on the game's device too (it may have no stream yet)
        void *dev = NULL, *mgr = NULL, *ctl = NULL, *ctl2 = NULL, *sav = NULL;
        static WCHAR id[SD_ID_MAX];
        if (SUCCEEDED(((SdGetDev_t)SND_VTC(en, 5))(en, g_sdGameId, &dev)) && dev) {
            if (SUCCEEDED(((SdActivate_t)SND_VTC(dev, 3))(dev, &kSdIidSessMgr2, 0x17, NULL, &mgr)) && mgr) {
                if (SUCCEEDED(((SdGetCtl_t)SND_VTC(mgr, 3))(mgr, NULL, 0, &ctl)) && ctl) {
                    if (SUCCEEDED(((SndQi_t)SND_VTC(ctl, 0))(ctl, &kSdIidSessCtl2, &ctl2)) && ctl2) SdSessIdent(ctl2, id);
                    else id[0] = 0;
                    if (SUCCEEDED(((SndQi_t)SND_VTC(ctl, 0))(ctl, &kSdIidSimpleVol, &sav)) && sav) {
                        SdSessOne(sav, ctl, id, &w, SD_SW_START);
                        ((SndRel_t)SND_VTC(sav, 2))(sav);
                    }
                    if (ctl2) ((SndRel_t)SND_VTC(ctl2, 2))(ctl2);
                    ((SndRel_t)SND_VTC(ctl, 2))(ctl);
                }
                ((SndRel_t)SND_VTC(mgr, 2))(mgr);
            }
            ((SndRel_t)SND_VTC(dev, 2))(dev);
        }
    }
    n = haveDs ? SdSweepAll(en, &w, SD_SW_START, &devs) : 0;  // (the default session again: SdSessOne counts each identity once)
    g_sdKeepN = 0;
    for (k = 0; k < w.nmarks; ++k)
        if (SndMarkKeepAtStart(marks[k].used, marks[k].st) && g_sdKeepN < SD_MUTED_MAX) {
            WCHAR ep[SDV_ID];  // v3.60 SD360: an entry of an output device Windows no longer has is dropped (it can never match)
            void *dv = NULL;
            HRESULT hg = S_OK;
            const int parsed = SdfMarkEndpoint(marks[k].id, ep, SDV_ID);
            if (parsed) {
                hg = ((SdGetDev_t)SND_VTC(en, 5))(en, ep, &dv);
                if (dv) ((SndRel_t)SND_VTC(dv, 2))(dv);
            }
            if (SdfMarkAbsent(parsed, hg) == SDF_MARK_DROP) {
                char e[SDV_NAME];
                SndDevNameAscii((const unsigned short *)ep, e, sizeof e);
                Log("sound: background: SH4Refined.muted named a sound session of the game on %s, an output device Windows no longer has "
                    "(hr %08lX): dropped (it can never be found again)", e, (unsigned long)hg);
                ++absent;
                continue;
            }
            g_sdKeep[g_sdKeepN++] = marks[k], ++kept;
        } else if (!SndMarkMayUnmute(marks[k].st)) ++pend;  // v3.58 SD358-003: a pending entry is dropped (found or not)
    if (had) SdMarkerWrite();  // only what is still to do stays named (v3.60 SD360: not the absent devices' entries)
    SdKeepCount();  // v3.61 SD361: the entries not found now are tried again (after a device change, in front again, at the exit)
    (void)absent;
    if (pend)  // v3.58 SD358-003: the remaining window (README, known limits): a SetMute that worked whose confirm never reached the file
        Log("sound: background: SH4Refined.muted named %d sound session(s) of the game as pending (a mute not confirmed when the game "
            "ended): left as they are, %d of them muted now (if the game stays silent, unmute it in the Windows Volume Mixer); the "
            "entries dropped", pend, w.pend);
    if (w.act)
        Log("sound: background: %d sound session(s) of the game were still muted by SH4 Refined (named in SH4Refined.muted: the game "
            "ended behind other windows): unmuted", w.act);
    if (w.left)
        Log("sound: background: %d sound session(s) of the game are muted in Windows (not by SH4 Refined): the game is muted in the "
            "Windows Volume Mixer; left as it is (unmute it there)", w.left);
    if (kept)
        Log("sound: background: SH4Refined.muted names %d session(s) not found at this start (another output device?): kept for a later "
            "start (30 days at most); unmuted as soon as their device is here (after a device change, in front again, at the exit)", kept);  // v3.61 SD361
    if (dropped) Log("sound: background: %d entr%s of SH4Refined.muted older than 30 days dropped", dropped, dropped == 1 ? "y" : "ies");
    InterlockedExchange(&g_sndSessOk, n > 0 && w.failed < n);
    if (g_sndSessOk)
        Log("sound: background: Mute by the sound session: %d session(s) of the game on %d output device(s) (\"%s\" among them); while "
            "another window is in front Refined mutes them (every sound at once, the keep-awake tone included) and in front again "
            "unmutes them on every output device (%s)", n, devs, game,
            g_sdFrontAll ? "every muted session of the game: [Sound] FrontUnmuteAll=1" : "only those it muted: [Sound] FrontUnmuteAll=0");  // v3.61 SD361
    else
        Log("sound: background: no sound session of the game to mute (%s): Background Mute by DirectSound's own focus rule (sounds "
            "that start from now on)", !haveDs ? "no sound device" : n < 0 ? "no list of output devices" : n == 0 ? "none found"
                                                                                    : "GetMute failed");
}
// a mute request (quiet = the re-sweep every 2 s behind other windows: a session the game opened meanwhile)
static void SdMuteReq(void *en, int quiet)
{
    SdSweep w;
    int devs = 0, n, ok;
    const DWORD t0 = GetTickCount();
    static LONG s_q, s_f;
    memset(&w, 0, sizeof w);
    n = SdSweepAll(en, &w, SD_SW_MUTE, &devs);
    ok = g_sdMutedN > 0 || (n > 0 && w.left == n);  // something is muted (all of them already were: muted anyway)
    if ((!quiet && g_sndSessOk) || w.act || w.failed || w.noid || w.nomark) {  // (without a session found so far: only when one turns up)
        if (LogQuota(&s_q, 40))
            Log("sound: background: muted %d%s sound session(s) of the game (%d output device(s); %lu ms; %d already muted, left alone)",
                w.act, quiet ? " more" : "", devs, (unsigned long)(GetTickCount() - t0), w.left);
        if (w.failed || w.full || w.noid || w.nomark) {  // v3.58 SD358-002: + nomark
            if (LogQuota(&s_f, 5))
                LogAnomaly("sound", "background: %d sound session(s) of the game could not be muted (hr %08lX%s%s%s): they go on behind other "
                           "windows", w.failed + w.full + w.noid + w.nomark, (unsigned long)w.hr, w.full ? "; Refined holds 16 at most" : "",
                           w.noid ? "; no session identity: a mute that could not be recognised after an exit is not made" : "",
                           w.nomark ? "; SH4Refined.muted could not be written: a mute it does not name is not made" : "");
        }
    }
    if (!ok && g_sndSessOk) {
        LogAnomaly("sound", "background: no sound session of the game could be muted (%d found%s): Background Mute by DirectSound's own "
                   "focus rule from now on (sounds that start from now on)", n < 0 ? 0 : n, n < 0 ? ", no list of output devices" : "");
        InterlockedExchange(&g_sndSessOk, 0);
    } else if (ok && !g_sndSessOk) {
        Log("sound: background: the game's sound session can be muted again: Background Mute by the sound session");
        InterlockedExchange(&g_sndSessOk, 1);
    }
}
// a held session changed by someone else (the callback's touch): the marker drops it; logged
static void SdTouchSeen(void)
{
    static LONG s_seen, s_q;
    const LONG seq = g_sdTouchSeq;
    int k;
    if (seq == s_seen) return;
    s_seen = seq;
    for (k = 0; k < g_sdMutedN; ++k)
        if (g_sdHeld[k].touched != SND_TOUCH_NONE && LogQuota(&s_q, 10))
            Log("sound: background: a sound session SH4 Refined had muted was %s in the Windows Volume Mixer while the game was behind "
                "other windows: left as you set it", g_sdHeld[k].touched == SND_TOUCH_UNMUTED ? "unmuted" : "unmuted and muted again");
    SdMarkerWrite();
}
// v3.61 SD361: an unmute that failed because its device is gone (AUDCLNT_E_DEVICE_INVALIDATED) is not a fault: it is done again
static int SdGoneHr(HRESULT hr) { return hr == (HRESULT)0x88890004L; }
// v3.61 SD361: every session of the game on every active output device, in front again (SD_SW_FRONT) or after a device change /
// at the exit (SD_SW_RETRY): the unmutes still to do, and with FrontUnmuteAll every muted session of the game (sndmute_sim.h)
static void SdPass(void *en, int kind, const WCHAR (*userIds)[SD_ID_MAX], int nuser, SdSweep *w, int *devs)
{
    memset(w, 0, sizeof *w);
    w->all = kind == SD_SW_FRONT && g_sdFrontAll;
    w->userIds = userIds, w->nuser = nuser;
    SdSweepAll(en, w, kind, devs);
    if (SdKeepCompact()) SdMarkerWrite();  // the done entries leave SH4Refined.muted
}
// v3.61 SD361: a retry pass (in front: after a device change or a move of the game's sound, at the start, at the exit)
static void SdRetryReq(void *en, const char *why)
{
    SdSweep w;
    int devs = 0;
    static LONG s_q;
    SdPass(en, SD_SW_RETRY, NULL, 0, &w, &devs);
    if (w.named && LogQuota(&s_q, 40))
        Log("sound: background: %d sound session(s) of the game that SH4 Refined had muted unmuted %s (an earlier unmute could not "
            "reach them: their device was not connected); %ld still to do", w.named, why, (long)g_sdRetryN);
}
static void SdUnmuteReq(void *en)  // v3.61 SD361: + en (the pass over every device after the held sessions)
{
    static WCHAR s_user[SD_MUTED_MAX][SD_ID_MAX];  // the sessions the user muted again in the Volume Mixer (left muted)
    int k, un = 0, already = 0, failed = 0, touched = 0, nuser = 0, gone = 0, devs = 0, left;
    HRESULT hr = S_OK;
    SdSweep w;
    static LONG s_q, s_p;
    for (k = 0; k < g_sdMutedN; ++k) {
        SdHeld *const s = &g_sdHeld[k];
        BOOL m = FALSE;
        HRESULT h = ((SdGetMute_t)SND_VTC(s->sav, 6))(s->sav, &m);
        if (s->touched != SND_TOUCH_NONE) {
            ++touched;  // the user's now: left as they set it
            if (s->touched == SND_TOUCH_USER && nuser < SD_MUTED_MAX) wcscpy_s(s_user[nuser++], SD_ID_MAX, s->id);  // v3.61 SD361
        } else if (SUCCEEDED(h) && !SndSessUnmuteAct(m != 0, SND_TOUCH_NONE)) ++already;
        else if (SUCCEEDED(h) && SUCCEEDED(h = ((SdSetMute_t)SND_VTC(s->sav, 5))(s->sav, FALSE, &kSdCtx))) ++un;
        else {
            ++failed, hr = h;
            gone += SdGoneHr(h);
            SdKeepAdd(s->id, s->t, SndMarkHeldState(s->conf));  // v3.61 SD361: still named: tried again (the pass below, a device change,
        }                                                       // the exit), else the next start unmutes it
        SdHeldDrop(k);
    }
    g_sdMutedN = 0;
    SdKeepCount();
    SdMarkerWrite();
    // v3.61 SD361: the game's sessions on every active device: a held one whose device came back under another interface, a
    // session Windows muted again on a device that returned, and (FrontUnmuteAll) any muted session of the game
    SdPass(en, SD_SW_FRONT, (const WCHAR (*)[SD_ID_MAX])s_user, nuser, &w, &devs);
    left = (long)g_sdRetryN < failed ? (int)g_sdRetryN : failed;  // this time's failures the pass could not do either
    if (LogQuota(&s_q, 40))
        Log("sound: background: unmuted %d sound session(s) of the game%s%s%s", un, already ? " (some were unmuted already)" : "",
            touched ? " (some were changed in the Windows Volume Mixer: left as set there)" : "",
            left ? " (some could not be: their device is not connected; again after the next device change, at the exit, else at the "
                   "next start)" : "");
    if (w.act && LogQuota(&s_p, 40))
        Log("sound: background: in front again: %d more sound session(s) of the game unmuted on %d output device(s) (%d SH4 Refined's own "
            "whose unmute had failed, %d other(s)%s)%s", w.act, devs, w.named, w.others,
            g_sdFrontAll ? ": every muted session of the game, [Sound] FrontUnmuteAll=1" : "",
            w.user ? "; the ones you muted again in the Volume Mixer are left" : "");
    if (left && gone < failed)  // a failure that is not a missing device
        LogAnomaly("sound", "background: %d sound session(s) of the game could not be unmuted (hr %08lX)", left, (unsigned long)hr);
    else if (left && LogQuota(&s_p, 40))
        Log("sound: background: %d sound session(s) of the game still to unmute: their output device is not connected (hr %08lX): "
            "unmuted when it is back (after the next device change), at the exit, else at the next start", left, (unsigned long)hr);
    if (w.failed && !SdGoneHr(w.hr))
        LogAnomaly("sound", "background: %d sound session(s) of the game could not be unmuted (hr %08lX)", w.failed, (unsigned long)w.hr);
}
static SdmState g_sdm;  // v3.61 SD361: the watch thread's passes (sndmute_sim.h); the watch thread only
static DWORD WINAPI SdThread(LPVOID haveDs)
{
    HMODULE ole = LoadLibraryA("ole32.dll");
    SdCoInit_t coInit = ole ? (SdCoInit_t)GetProcAddress(ole, "CoInitializeEx") : NULL;
    SdCoCreate_t coCreate = ole ? (SdCoCreate_t)GetProcAddress(ole, "CoCreateInstance") : NULL;
    void *en = NULL, *dev = NULL;
    char game[96], now[96];
    HRESULT h;
    int pending = 0, gone = 0, ok = 0, wantMute = 0;
    const char *burstWhy = "";  // v3.61 SD361: what started the burst of passes (the retry's log line)
    const char *const noMute = g_sndSessOn ? "; Background Mute by DirectSound's own focus rule" : "";  // v3.58 SD358
    g_sdCoFree = ole ? (SdCoFree_t)GetProcAddress(ole, "CoTaskMemFree") : NULL;
    g_sdPvClear = ole ? (SdPvClear_t)GetProcAddress(ole, "PropVariantClear") : NULL;
    if (!coInit || !coCreate || !g_sdCoFree) {
        Log("sound: device watch: ole32.dll's COM functions are not there: no device watch%s", noMute);
        return 0;
    }
    __try {
        h = coInit(NULL, 0 /*COINIT_MULTITHREADED*/);
        if (FAILED(h)) {
            Log("sound: device watch: CoInitializeEx hr %08lX: no device watch%s", (unsigned long)h, noMute);
        } else if (FAILED(h = coCreate(&kSdClsidEnum, NULL, 0x17 /*CLSCTX_ALL*/, &kSdIidEnum, &en)) || !en) {
            Log("sound: device watch: no MMDevice enumerator (hr %08lX): no device watch%s", (unsigned long)h, noMute);
        } else {
            ok = 1;
            g_sdGameId[0] = 0;
            if (haveDs && SUCCEEDED(((SdDefault_t)SND_VTC(en, 4))(en, 0, 0, &dev)) && dev) {
                WCHAR *id = NULL;
                if (SUCCEEDED(((SdGetId_t)SND_VTC(dev, 5))(dev, &id)) && id) {
                    wcsncpy_s(g_sdGameId, sizeof g_sdGameId / sizeof g_sdGameId[0], id, _TRUNCATE);
                    g_sdCoFree(id);
                }
                ((SndRel_t)SND_VTC(dev, 2))(dev);
            }
            if (g_sdvOn) {  // v3.60 SD360: the output devices for the row and the follow; the game's own is the Audio Device it opened
                int i;
                SdvRefresh(en);
                EnterCriticalSection(&g_sdCs);
                if (haveDs && g_sdvStartChosen == 1)
                    for (i = 0; i < g_sdvN; ++i)
                        if (g_sdvList[i].hasGuid && !memcmp(&g_sdvList[i].guid, &g_sdvGuid, sizeof(GUID)))
                            wcscpy_s(g_sdGameId, sizeof g_sdGameId / sizeof g_sdGameId[0], g_sdvList[i].id);
                LeaveCriticalSection(&g_sdCs);
                InterlockedIncrement(&g_sdvSeq);
            }
            SdName(en, g_sdGameId, game, sizeof game);
            if (g_sndDevWatch || g_sdvOn) {  // v3.58 SD358: the watch and the session mute share this thread; each has its own switch  // v3.60 SD360: + the device list
                h = ((SdRegister_t)SND_VTC(en, 6))(en, &g_sdNotify);
                if (FAILED(h))
                    Log("sound: device: the game plays on \"%s\"; the device watch could not register (hr %08lX): changes are not logged%s",
                        game, (unsigned long)h, g_sdvOn ? " and the game's sound does not follow them; the Audio Device list is the start's" : "");
                else
                    Log("sound: device: the game plays on \"%s\" (%s); a change of Windows' default device is logged (%s)", game,
                        !haveDs ? "no sound device when the game started" : g_sdvStartChosen == 1 ? "your Audio Device"
                                                                          : "Windows' default when its sound started",
                        g_sdfOn && g_sdvOn ? "the game's sound follows the device: Sound > Audio Device"
                                           : "DirectSound stays on the device it started with: restart the game to use another one");  // v3.60 SD360
            }
            if (g_sndSessOn) SdSessStart(en, haveDs != NULL, game);  // v3.58 SD358
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("sound", "device watch: the start faulted: no device watch%s", noMute);
        InterlockedExchange(&g_sndSessOk, 0);
        return 0;
    }
    if (!ok) return 0;
    InterlockedExchange(&g_sdAlive, 1);
    SdmArm(&g_sdm, GetTickCount());  // v3.61 SD361: the start's burst (an SH4Refined.muted entry whose session opens late)
    burstWhy = "at the start";
    for (;;) {
        LONG st;
        int devEvent = 0;  // v3.61 SD361: a device came, went, changed, or the game's sound moved: a burst of passes
        const DWORD wr = WaitForSingleObject(g_sdEvt, g_sndSessOn ? SdmWaitMs(&g_sdm, GetTickCount(), wantMute, (int)g_sdRetryN) : INFINITE);  // v3.61 SD361: was 2 s behind, else INFINITE
        (void)wr;
        __try {
            if (InterlockedExchange(&g_sdfMoved, 0)) {  // v3.60 SD360: the game's sound is on another device now
                WCHAR gid[256];
                devEvent = 1;  // v3.61 SD361
                EnterCriticalSection(&g_sdCs);
                wcscpy_s(gid, sizeof gid / sizeof gid[0], g_sdGameId);
                LeaveCriticalSection(&g_sdCs);
                SdName(en, gid, game, sizeof game);
                gone = 0, pending = 0;
                InterlockedExchange(&g_sdGameState, -1);
            }
            if (InterlockedExchange(&g_sdvDirty, 0)) {  // v3.60 SD360: a device came, went or changed: the list again
                devEvent = 1;  // v3.61 SD361 (also with AudioDevice=0)
                if (g_sdvOn) {
                    SdvRefresh(en);
                    InterlockedExchange(&g_sdfEvt, 1);
                }
            }
            if (InterlockedExchange(&g_sdNewDefault, 0)) {
                WCHAR id[256];
                int isGame, k;
                static LONG s_q;
                devEvent = 1;  // v3.61 SD361
                EnterCriticalSection(&g_sdCs);
                wcscpy_s(id, sizeof id / sizeof id[0], g_sdNewId);
                LeaveCriticalSection(&g_sdCs);
                isGame = id[0] && SdnIsGame(id);  // v3.60 SD360: under g_sdCs
                k = SndDevStep(isGame, &pending);
                SdName(en, id, now, sizeof now);
                if (k != SND_DEV_SAME && LogQuota(&s_q, 20)) {
                    if (k == SND_DEV_BACK)
                        Log("sound: device: the default sound device is the game's \"%s\" again: nothing to do", now);
                    else if (g_sdfOn && g_sdvOn)  // v3.60 SD360
                        Log("sound: device: the default sound device changed to \"%s\" (the game plays on \"%s\"): %s", now, game,
                            g_sdvHave ? "the game's sound follows it only while your Audio Device is not connected"
                                      : "the game's sound follows it (Audio Device Default)");
                    else
                        Log("sound: device: the default sound device changed to \"%s\"; restart the game to use it (the game keeps "
                            "playing on \"%s\": DirectSound stays on the device it started with%s)",
                            now, game, g_sdfOn ? "" : "; [Sound] FollowDevice=0");
                }
            }
            st = InterlockedExchange(&g_sdGameState, -1);
            if (st != -1) {
                static LONG s_q;
                const int nowGone = st != 1;
                devEvent = 1;  // v3.61 SD361
                if (nowGone != gone && LogQuota(&s_q, 10)) {
                    if (g_sdfOn && g_sdvOn)  // v3.60 SD360: the follow makes the sound again
                        Log(nowGone ? "sound: device: the game's sound device \"%s\" is %s: the game's sound moves to the next device in a "
                                      "moment (the follow: your Audio Device, else Windows' default)%s"
                                    : "sound: device: the game's sound device \"%s\" is %s again: the game's sound is made again on it%s",
                            game, SndDevStateName((unsigned long)st),
                            g_sndGuardIn[SDB_SITE_MUSIC] || g_sndGuardIn[SDB_SITE_STREAM]
                                ? "; until then the lost-device guard keeps the game running silent" : "");
                    else
                    Log(nowGone ? "sound: device: the game's sound device \"%s\" is %s: no game sound until it is back (restart the game "
                                  "to use another device)%s"  // v3.59 SD359: + the guard
                                : "sound: device: the game's sound device \"%s\" is %s again (if the game stays silent, restart it)",
                        game, SndDevStateName((unsigned long)st),
                        g_sndGuardIn[SDB_SITE_MUSIC] || g_sndGuardIn[SDB_SITE_STREAM]
                            ? "; the lost-device guard keeps the game running: its new sounds are silent until a restart" : "");
                }
                gone = nowGone;
            }
            InterlockedExchange(&g_sndDevNote, (pending || gone) && !(g_sdfOn && g_sdvOn));  // v3.60 SD360: no "restart" line while it follows
            if (g_sndSessOn) {  // v3.58 SD358: the game thread's mute / unmute requests (SndBgTick, SndBgExit)
                const LONG q = InterlockedExchange(&g_sndMuteReq, SDM_REQ_NONE);
                const DWORD t = GetTickCount();
                SdTouchSeen();  // v3.58 SD358-001: a held session changed in the Volume Mixer
                if (g_sdMarkDirty) SdMarkerWrite();  // v3.58 SD358-003: the last marker write failed: again (a confirm, a clean-up)
                if (devEvent) SdmArm(&g_sdm, t), burstWhy = "after a device change";  // v3.61 SD361: quick passes for 4 s (behind: mute the new session; in front: the retries)
                if (q == SDM_REQ_MUTE) {
                    wantMute = 1;
                    SdMuteReq(en, 0);
                    g_sdm.lastMute = t;
                } else if (q == SDM_REQ_UNMUTE) {
                    wantMute = 0;
                    SdUnmuteReq(en);  // v3.61 SD361: + the pass over every device
                    SdmArm(&g_sdm, t), g_sdm.lastRetry = t, burstWhy = "in front again";
                } else if (q == SDM_REQ_RETRY) {  // v3.61 SD361: the exit in front with unmutes still to do
                    SdRetryReq(en, "at the exit");
                } else if (SdmDueMute(&g_sdm, t, wantMute)) {  // v3.61 SD361: by time (was the wait's timeout only)
                    SdMuteReq(en, 1);
                    g_sdm.lastMute = t;
                } else if (SdmDueRetry(&g_sdm, t, wantMute, (int)g_sdRetryN)) {  // v3.61 SD361
                    SdRetryReq(en, burstWhy);
                    g_sdm.lastRetry = t;
                }
                if (q != SDM_REQ_NONE && g_sdDone) SetEvent(g_sdDone);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            static LONG s_f;
            if (LogQuota(&s_f, 3)) LogAnomaly("sound", "device watch: a change faulted while it was looked at");
            if (g_sdDone) SetEvent(g_sdDone);
        }
    }
}
static void SdStart(void *ds)  // the first frame (the game's DirectSound exists by then)
{
    HANDLE t;
    if (!g_sndDevWatch && !g_sndSessOn && !g_sdvOn) return;  // v3.58 SD358: the thread also mutes the game's sessions (SessionMute)  // v3.60 SD360: + the device list
    InitializeCriticalSection(&g_sdCs);
    g_sdCsOk = 1;  // v3.60 SD360
    g_sdEvt = CreateEventA(NULL, FALSE, FALSE, NULL);
    g_sdDone = CreateEventA(NULL, FALSE, FALSE, NULL);  // v3.58 SD358
    t = g_sdEvt && g_sdDone ? CreateThread(NULL, 0, SdThread, ds, 0, NULL) : NULL;
    if (!t) {
        Log("sound: device watch: no thread (error %lu): none%s", GetLastError(),
            g_sndSessOn ? "; Background Mute by DirectSound's own focus rule" : "");
        return;
    }
    CloseHandle(t);
}
// v3.58 SD358: the frame end, after the focus look (the game thread): the mute request, the buffer sites, the keep-awake tone
static void SndBgTick(void)
{
    const int behind = g_sndFront == 0 && !(g_sndExitAt && GetTickCount() - g_sndExitAt < 3000);
    const int want = SndBgWantMute((int)g_sndBg, behind);
    const int sess = g_sndSessOn && g_sdAlive && g_sndSessOk;
    static LONG s_q;
    if (g_sndSessOn && g_sdAlive && want != g_sndMuteWant) {
        g_sndMuteWant = want;
        InterlockedExchange(&g_sndMuteReq, want);
        SetEvent(g_sdEvt);
    }
    SndBgSync();
    SndKeepHoldSet(SndKeepHold(want, sess));
    if (want && !sess) {  // Mute without a session: the sounds that carry the global focus go on until they end
        if (!g_sndStaleShown) {
            const int n = SndBgStale();
            g_sndStaleShown = 1;
            if (n && LogQuota(&s_q, 20))
                Log("sound: background: %d of the game's sounds carry the global focus and go on behind other windows until they end (no "
                    "sound session to mute: DirectSound's focus rule mutes the sounds that start from now on)", n);
        }
    } else {
        g_sndStaleShown = 0;
    }
}
// v3.58 SD358: WM_CLOSE (the game thread, HookProc): the sessions Refined muted are unmuted before the game goes (Windows
// would keep them muted for the next start: that start unmutes them too, by the marker)
static void SndBgExit(void)
{
    DWORD r;
    int behind;  // v3.61 SD361
    if (!g_sndOn) return;
    g_sndExitAt = GetTickCount() | 1;
    SndGoneLine("the window closes");  // v3.59 SD359
    SdfExitLine();  // v3.60 SD360
    if (!g_sndSessOn || !g_sdDone || !SdmExitAsk(g_sdAlive != 0, g_sndMuteWant, (int)g_sdRetryN)) return;  // v3.61 SD361: + the unmutes still to do
    behind = g_sndMuteWant;
    g_sndMuteWant = 0;
    ResetEvent(g_sdDone);
    InterlockedExchange(&g_sndMuteReq, behind ? SDM_REQ_UNMUTE : SDM_REQ_RETRY);
    SetEvent(g_sdEvt);
    r = WaitForSingleObject(g_sdDone, 500);
    if (behind)
        Log("sound: background: the window closes behind other windows: the game's sound sessions unmuted first (%s)",
            r == WAIT_OBJECT_0 ? "done" : "no answer in 0.5 s: the next start unmutes them");
    else  // v3.61 SD361
        Log("sound: background: the window closes: the sound sessions of the game still to unmute tried once more (%s; %ld left for the "
            "next start)", r == WAIT_OBJECT_0 ? "done" : "no answer in 0.5 s", (long)g_sdRetryN);
}
static void SndFirstFrame(void)
{
    char spk[64] = "unknown", p3[160] = "", p2[160] = "";
    void *ds = SND_HAVE ? SND_DEV : NULL;
    const int saved = SND_BYTE;
    if (g_sndGuardWait) SndGuardInstall(1);  // v3.59 SD359: every DllMain has run: Playable Eileen's guard is in, or not
    if (g_sndMigrate) {
        const int m = SndModeFromByte(saved, -1);
        if (g_sndMigrate == 2)
            Log("sound: [Sound] Mode=\"%s\" is not a mode (Mono, Stereo, Headphones, Surround): %s, from the save's Sound %d (%s)",
                g_sndModeRaw, kSndModeName[m], saved, saved >= 0 && saved <= 2 ? kSndByteName[saved] : "not a stock value");
        else
            Log("sound: first start: [Sound] Mode=%s, from the save's Option 1 Sound %d (%s)", kSndModeName[m], saved,
                saved >= 0 && saved <= 2 ? kSndByteName[saved] : "not a stock value: Stereo");
        InterlockedExchange(&g_sndMode, m);
        SndIniWrite("Mode", kSndModeName[m], "the Sound mode");
    } else if (SND_BYTE != SndModeByte(SndModeNow())) {
        Log("sound: the save's Sound %d (%s) differs from [Sound] Mode=%s: the ini's mode is used (Sound %d)", saved,
            saved >= 0 && saved <= 2 ? kSndByteName[saved] : "not a stock value", kSndModeName[SndModeNow()],
            SndModeByte(SndModeNow()));
    }
    SndRebuild();
    SndApplyEngine("the start");
    if (SndModeNow() == SND_MODE_MONO && g_sndMonoFold) SndMusicFold(1, "the start in Mono");
    if (ds) {
        __try {
            DWORD c = 0;
            if (SUCCEEDED(((SndSpk_t)SND_VTC(ds, 8))(ds, &c)))
                sprintf_s(spk, sizeof spk, "%s (%08lX)", SndSpeakerName(c), (unsigned long)c);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            strcpy_s(spk, sizeof spk, "the query faulted");
        }
        if (g_sndRevOn) {
            int ok3 = 0, ok2 = 0;
            __try {
                ok3 = SndProbe(ds, 1, p3, sizeof p3);
                ok2 = SndProbe(ds, 0, p2, sizeof p2);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                strcpy_s(p3, sizeof p3, "the probe faulted");
            }
            InterlockedExchange(&g_sndRevProbe, ok3 && ok2);
            if (!(ok3 && ok2)) LogAnomaly("sound", "Room Reverb: DirectSound would not make a buffer with the Waves Reverb (%s; %s): "
                                          "no reverb this session", p3, p2[0] ? p2 : "-");
        }
    } else {
        InterlockedExchange(&g_sndRevProbe, 0);
        strcpy_s(spk, sizeof spk, "no sound device");
    }
    SndRevApply();
    SndTextsDynamic();
    Log("sound: Mode %s (the game's Sound %d, engine %d), pan law %s, Stereo Width %d %%, Headphones floor -%d dB, Room Reverb %s "
        "(%s), Night Mode %s, Voice volume %d %%%s, Mono fold %s; speakers %s",  // v3.73 P1
        kSndModeName[SndModeNow()], SND_BYTE, SND_STATE, g_sndPanOn ? "Smooth" : g_sndLawStock ? "Stock" : "Stock (no hook)",
        (int)g_sndWidth, g_sndFloor / 100, kSndRevName[g_sndReverb],
        !g_sndRevOn ? "not installed" : g_sndRevProbe == 1 ? "probe ok" : "PROBE FAILED: none", kSndNightName[g_sndNight],
        (int)g_sndVoice, g_sndVolOn ? "" : " (no volume hook: no effect)", g_sndMonoOn || g_sndMusicOn ? "on" : "off", spk);
    if (p3[0]) LogV("sound: reverb probe: %s; %s", p3, p2);
    g_sndMinuteAt = GetTickCount();
    SndKeepStart(ds);  // v3.56 SD356: the keep-awake buffer
    SdStart(ds);       // v3.56 SD356: the device watch (its own thread)
}

// ---------------------------------------------------------------- the frame end (FrameEndC, the game thread, every frame)
// v3.119.0 SND3119: what Night Mode and Room Reverb did in the minute
static void SndMinuteNew(void)
{
    LONG d[3], u[3], r[2][SND_RS_N], got = 0, all = 0;
    char env[120] = "";
    size_t at = 0;
    int i, k;
    for (i = 0; i < 3; ++i) d[i] = InterlockedExchange(&g_sndNightDn[i], 0), u[i] = InterlockedExchange(&g_sndNightUp[i], 0);
    if (d[0] || u[0])
        LogV("sound: minute: Night Mode: %ld volume(s) down (by %.1f dB on average, %.1f at most), %ld up (by %.1f on average, %.1f at most)",
             d[0], d[0] ? d[1] / 100.0 / d[0] : 0.0, d[2] / 100.0, u[0], u[0] ? u[1] / 100.0 / u[0] : 0.0, u[2] / 100.0);
    for (k = 0; k < SND_RS_N; ++k)
        for (i = 0; i < 2; ++i) all += r[i][k] = InterlockedExchange(&g_sndRevC[i][k], 0);
    for (k = 0; k < 12; ++k) {
        const LONG n = InterlockedExchange(&g_sndRevEnv[k], 0);
        got += n;
        if (n && at + 24 < sizeof env) at += (size_t)sprintf_s(env + at, sizeof env - at, "%s%d x %ld", at ? ", " : "", k, n);
    }
    if (all)
        LogV("sound: minute: Room Reverb %s: of %ld sound(s) that started %ld got the echo (3D %ld, 2D %ld%s%s); without: %ld while it was off, "
             "%ld menu and other flat ones, %ld music, %ld refused", kSndRevName[g_sndReverb], all, got, r[1][SND_RS_GOT], r[0][SND_RS_GOT],
             at ? "; area preset " : "", env, r[0][SND_RS_OFF] + r[1][SND_RS_OFF], r[0][SND_RS_FLAT], r[0][SND_RS_MUSIC],
             r[0][SND_RS_REFUSED] + r[1][SND_RS_REFUSED]);
}
// the frame end: the playing sounds follow Room Reverb, the row's sound, the first sound with the echo (once per switch)
static void SndRevTick(void)
{
    static LONG s_q, s_q2;
    if (g_sndRevRedo > 0 && !InterlockedDecrement(&g_sndRevRedo)) {
        SdfCount c;
        const int n = SdfRevAgain(&c);
        if (n && LogQuota(&s_q, 40))
            Log("sound: Room Reverb %s: %d playing sound(s) made again from where they were: %d with the echo, %d playing on, %d left as they were",
                g_sndCpuClass > 1 ? kSndRevName[g_sndReverb] : "Off", n, c.rev, c.play, c.fails);
        if (InterlockedExchange(&g_sndRevSample, 0) && g_sndRevOn && g_sndRevProbe == 1) {
            const float v = *(volatile float *)0x13CDBD4 * 127.0f;  // the Effects Volume, as 0x56CC40 takes it
            const int vol = v <= 0.0f ? 0 : v >= 127.0f ? 127 : (int)v;
            ((int(__cdecl *)(int, int, int, int, int, int))0x56EF60)(0xF, SND_REV_SAMPLE, vol, 64, 0, 1);  // SdTrgPlayPanned: a 2D sound WITH the effect
        }
    }
    if (g_sndRevFirst > 0) {
        const LONG f = InterlockedExchange(&g_sndRevFirst, -1) - 1;
        const float *const p = (const float *)(ULONG_PTR)(0x601818 + 16 * (f / 100));  // the game's own preset: input gain, mix, ms
        if (LogQuota(&s_q2, 20))
            Log("sound: Room Reverb: the first sound with the echo has started (%s, area preset %ld: %.0f dB, %.1f s)", f % 100 ? "3D" : "2D",
                f / 100, p[1], p[2] / 1000.0f);
    }
}
static void SndMinute(void)
{
    LONG c[SNC_N], mono;
    int k, any = 0;
    for (k = 0; k < SNC_N; ++k) any |= (c[k] = InterlockedExchange(&g_sndC[k], 0)) != 0;
    mono = InterlockedExchange(&g_sndMonoBlocks, 0);
    if (!any && !mono) return;
    LogV("sound: minute: volumes 2D %ld, 3D %ld, streams %ld (Night Mode %s: %ld changed); pans 2D %ld (one ear only %ld; the "
         "stock law %ld), streams %ld (one ear only %ld; the stock law %ld); Mono: %ld stream block(s) folded, %ld music fold(s); "
         "Mode %s, engine %d",
         c[SNC_V2D], c[SNC_V3D], c[SNC_VSTR], kSndNightName[g_sndNight], c[SNC_NIGHT], c[SNC_P2D], c[SNC_P2D_ONE], c[SNC_P2D_STOCKONE],
         c[SNC_PSTR], c[SNC_PSTR_ONE], c[SNC_PSTR_STOCKONE], mono, c[SNC_MUSICFOLD], kSndModeName[SndModeNow()], SND_STATE);
    SndMinuteNew();
    if (c[SNC_VOICE])  // v3.73 P1
        LogV("sound: minute: Voice Volume %d %%: %ld voice volume(s) lowered", (int)g_sndVoice, c[SNC_VOICE]);
    if (c[SNC_Z2D] || c[SNC_Z3D] || c[SNC_ZSTR])  // v3.58 SD358
        LogV("sound: minute: volume 0: %ld 2D, %ld 3D, %ld stream volume(s) set to silence (the game's own 0; it gives DirectSound -60 dB)",
             c[SNC_Z2D], c[SNC_Z3D], c[SNC_ZSTR]);
}
static void SndFrameTick(void)
{
    if (!g_sndOn || g_sndTickOff) return;
    __try {
        int b;
        if (!SND_OPTS_READ) return;  // the Options block is not read from the save yet
        if (!g_sndStarted) {
            g_sndStarted = 1;
            SndFirstFrame();
            SndVoiceMapTick(1);  // v3.73 P1: the voice entries' slot map (sound.pac's table is read by then)
        }
        SndVoiceMapTick(0);  // v3.73 P1: again when the table changed (checked about once a second)
        b = SND_BYTE;
        if (!g_sndRowOn && b != SndModeByte(SndModeNow()) && b >= 0 && b <= 2) {
            SndSetMode(SndModeFromByte(b, SndModeNow()), "the game's own Sound row");  // no Refined row: the byte decides
        } else if (b != SndModeByte(SndModeNow())) {
            static LONG s_q;
            if (LogQuota(&s_q, 20))
                Log("sound: the Options block's Sound came in as %d (a save's or the memory card's copy): %d for Mode %s", b,
                    SndModeByte(SndModeNow()), kSndModeName[SndModeNow()]);
            SND_BYTE = (BYTE)SndModeByte(SndModeNow());
        }
        {  // v3.52 MERGE: the re-apply waits while Quick Load from the pause holds the sound (sound_sim.h SndKeepStep)
            static int s_waited;
            const int k = SndKeepStep(SND_CACHE, SND_BYTE, QlSoundHeld());
            if (k == SND_KEEP_WAIT && !s_waited) {
                s_waited = 1;
                LogV("sound: the engine was told Sound %d but the Options say %d: applied after Quick Load gives the sound back",
                     SND_CACHE, SND_BYTE);
            }
            if (k == SND_KEEP_APPLY) {  // the Options "No" discard of the stock row (and anything else that skipped the apply)
                static LONG s_q;
                if (LogQuota(&s_q, 20))
                    Log("sound: the engine was told Sound %d but the Options say %d (the game's discard skips Sound): applied%s",
                        SND_CACHE, SND_BYTE, s_waited ? " (after Quick Load's hold)" : "");
                s_waited = 0;
                SND_APPLY(SND_BYTE);
            }
        }
        if (GetTickCount() - g_sndMinuteAt >= 60000) {
            g_sndMinuteAt = GetTickCount();
            SndMinute();
            SndGoneLine("the minute");  // v3.59 SD359: while it grows
        }
        if (InterlockedExchange(&g_sndRedo, 0)) SndRedoAll();  // v3.119.0 SND3119: a setting changed: heard at once
        SndRevTick();
        SndFocusTick();  // v3.56 SD356
        SndBgTick();     // v3.58 SD358: Mute by the sound session, the buffer sites, the keep-awake tone behind other windows
        SndKeepCheck();
        SdfTick();  // v3.60 SD360: the device list for the row; the follow
        if (g_sndDevNote != g_sndDevNoteShown) {  // the device watch's thread set it: the Sound Mode line follows here
            g_sndDevNoteShown = g_sndDevNote;
            SndTextsDynamic();
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_sndTickOff = 1;
        LogAnomaly("sound", "the frame-end work faulted: the Sound mode is no longer kept in step this session");
    }
}
// LoadOptions (0x570D11 / 0x571DED, a save loads its own Options block): Sound is a device setting, not per save
static void SndLoadKeep(void)
{
    const int b = SndModeByte(SndModeNow());
    if (!g_sndOn || g_sndMode < 0 || SND_BYTE == b) return;
    {
        static LONG s_q;
        if (LogQuota(&s_q, 20))
            LogV("sound: the loaded save's Options say Sound %d: kept %d (Mode %s; a device setting, not per save)", SND_BYTE, b,
                 kSndModeName[SndModeNow()]);
    }
    SND_BYTE = (BYTE)b;
}

// ---------------------------------------------------------------- Options: Option 1's Sound row and the Sound page
static int __cdecl SndModeGet(void)
{
    if (g_sndMode >= 0 && g_sndMode < SND_MODE_N) return (int)g_sndMode;
    return SndModeFromByte(SND_BYTE, -1);
}
static int __cdecl SndRowDesc(void) { return MSG_V52 + SNDM_D_MODE; }
static int __cdecl SndRowIn(BYTE *cfg, int count)  // Sound Mode: Left / Right / the arrows step the mode  // v3.54 OL34: a plain value row (no Enter: the Sound page is top page 3)
{
    int v;
    (void)cfg;
    (void)count;
    v = StepValue(SndModeGet(), SND_MODE_N);
    if (v >= 0) {
        if (g_sndMode < 0) InterlockedExchange(&g_sndMode, SndModeGet());
        SndSetMode(v, "Options");
    }
    return 0;
}
static int __cdecl SndWidthGet(void) { return ((int)g_sndWidth + SND_WIDTH_STEP / 2) / SND_WIDTH_STEP; }
static int __cdecl SndWidthIn(BYTE *cfg, int count)
{
    const int v = StepValue(SndWidthGet(), 11);
    (void)cfg;
    (void)count;
    if (v >= 0) SndSetWidth(v * SND_WIDTH_STEP, "Options");
    return 0;
}
static int __cdecl SndWidthDesc(void) { return MSG_V52 + SNDM_D_WIDTH; }
static int __cdecl SndRevGet(void) { return (unsigned)g_sndReverb < SND_REV_N ? (int)g_sndReverb : 0; }
static int __cdecl SndRevIn(BYTE *cfg, int count)
{
    const int v = StepValue(SndRevGet(), SND_REV_N);
    (void)cfg;
    (void)count;
    if (v >= 0) SndSetReverb(v, "Options");
    return 0;
}
static int __cdecl SndRevDesc(void) { return MSG_V52 + SNDM_D_REV; }
static int __cdecl SndNightGet(void) { return (unsigned)g_sndNight < SND_NIGHT_N ? (int)g_sndNight : 0; }
static int __cdecl SndNightIn(BYTE *cfg, int count)
{
    const int v = StepValue(SndNightGet(), SND_NIGHT_N);
    (void)cfg;
    (void)count;
    if (v >= 0) SndSetNight(v, "Options");
    return 0;
}
static int __cdecl SndNightDesc(void) { return MSG_V52 + SNDM_D_NIGHT; }
// v3.74 BARS374: Voice Volume is the stock gauge (volbar_sim.h): the getter answers the lit segments 0 .. 10 (the nearest to
// the percent; a percent off the segments is shown so and kept until the row changes), the input steps one segment clamped
// at both ends with the stock bar's sound (0x524C00's gate and 0x9C45); without the 0x525672 stub the ids show the percent.
static int __cdecl SndVoiceGet(void) { return VbSegOfPct((int)g_sndVoice); }  // v3.73 P1: Voice Volume  // v3.74 BARS374: 0 .. 10 segments (was 0 .. 20 steps of 5 %)
static int __cdecl SndVoiceIn(BYTE *cfg, int count)
{
    int pad = ((Fn1)0x4F85A0)(0), left, v;  // v3.77 VVR377: InputMenuKeyRepeat (the stock bars' call, every frame): a held Left / Right repeats (a first step, 16 calls, then every second call); was 0x5542C0 (new presses only)
    (void)cfg;
    (void)count;
    if (!((Fn2)0x4F84A0)(0, 0x11) && !(*(int *)0x1092214 && ((Fn0)0x405490)()) &&
        !(*(int *)0x1092218 && ((Fn0)0x405490)()) && !(pad & 0x0C))
        return 0;  // (StepValue's gate: no Left / Right this frame)
    left = (pad & 4) || (*(int *)0x1092214 && ((Fn0)0x405490)());
    v = VbSegStep(SndVoiceGet(), left);
    if (v < 0) return 0;  // already at that end: no change, no sound (as the stock bar)
    ((Fn1)0x56CC40)(0x9C45);  // the stock bar's step sound (0x524CBC)
    SndSetVoice(VbPctOfSeg(v), "Options");
    return 0;
}
static int __cdecl SndVoiceDesc(void) { return MSG_V52 + SNDM_D_VOICE; }
static int __cdecl SndBgGet(void) { return g_sndBg ? 1 : 0; }  // v3.56 SD356: Background (inert without its sites)
static int __cdecl SndBgIn(BYTE *cfg, int count)
{
    const int v = StepValue(SndBgGet(), SND_BG_N);
    (void)cfg;
    (void)count;
    if (v >= 0 && g_sndBgOn) SndSetBg(v, "Options");
    return 0;
}
static int __cdecl SndBgDesc(void) { return SDM_BASE + SDM_D_BG; }
static int __cdecl SndBackDesc(void) { return MSG_V52 + SNDM_D_BACK; }
static int __cdecl SndBackIn(BYTE *cfg, int count)  // Enter fades back to Option 1, on Sound
{
    (void)cfg;
    (void)count;
    if (!((Fn2)0x4F84A0)(0, 0x11)) return 0;
    InterlockedExchange(&g_subReq, REQ_BACK);
    ((Fn1)0x56CC40)(0x9C42);  // the stock confirm sound (0x5261CB)
    return SubPageExit();
}
// ApplyAspectMenu, before InstallPages: the page's table, from Option 1's stock Exit record (row 6)
static void SndBuildPage(const DWORD *stockRows)
{
    if (!g_sndOn) return;
    FillRow(g_rowsSnd, SndWidthIn, SndWidthGet, g_sndWidthIds, 11, MSG_V52 + SNDM_L_WIDTH, SndWidthDesc);
    FillRow(g_rowsSnd + 7, SndRevIn, SndRevGet, g_sndRevIds, SND_REV_N, MSG_V52 + SNDM_L_REV, SndRevDesc);
    FillRow(g_rowsSnd + 14, SndNightIn, SndNightGet, g_sndNightIds, SND_NIGHT_N, MSG_V52 + SNDM_L_NIGHT, SndNightDesc);
    FillRow(g_rowsSnd + 21, SndBgIn, SndBgGet, g_sndBgIds, SND_BG_N, SDM_BASE + SDM_L_BG, SndBgDesc);  // v3.56 SD356: row 3
    FillRow(g_rowsSnd + 28, SdvIn, SdvGet, g_sdvIds, SDV_MAX, SDVM_BASE + SDVM_L, SdvDesc);  // v3.60 SD360: row 4 Audio Device
    FillRow(g_rowsSnd + 35, SndVoiceIn, SndVoiceGet, g_sndVoiceIds, 100 / SND_VOICE_STEP + 1, MSG_V52 + SNDM_L_VOICE, SndVoiceDesc);  // v3.73 P1: row 5 Voice Volume
    memcpy(g_rowsSnd + 42, stockRows + 6 * 7, 7 * 4);  // v3.56 SD356: Back is row 4 (was 3)  // v3.60 SD360: row 5  // v3.73 P1: row 6
    g_rowsSnd[42 + 0] = (DWORD)(ULONG_PTR)SndBackIn;
    g_rowsSnd[42 + 5] = MSG_V52 + SNDM_L_BACK;
    g_rowsSnd[42 + 6] = (DWORD)(ULONG_PTR)SndBackDesc;
    g_rowsSnd[49] = 0;
    g_opTable[OP_SND] = g_rowsSnd;
    g_opCount[OP_SND] = 7;  // v3.60 SD360: 5 -> 6  // v3.73 P1: 7
    g_opTitle[OP_SND] = MSG_V52 + SNDM_T;
    g_sndPageBuilt = 1;
}
// ApplyAspectMenu, after InstallPages and FnRowInstall (which may have made Option 1 a copy with the Menu Font row): row 5
// (the stock Sound row: input 0x524B60, getter 0x413C70 (cfg+0xC), values 0x654C20, 3 values, label 0x24, description
// 0x525460) gets the four modes and Enter
static void SndRowInstall(void)
{
    DWORD *t = g_opTable[0], *r;
    if (!g_sndOn) return;
    if (!g_pagesOn) {
        Log("sound: no Options pages (see above): the stock Sound row; [Sound] in SH4Refined.ini still applies");
        return;
    }
    r = t ? t + 5 * 7 : NULL;
    if (!t || g_opCount[0] < 7 || r[0] != 0x524B60 || r[1] != 0x413C70 || r[3] != 0x654C20 || r[4] != 3 || r[5] != 0x24 ||
        r[6] != 0x525460) {
        Log("sound: Option 1's Sound row is not the stock one (%p, %d rows): it stays Monaural / Stereo / Dolby Digital (the "
            "byte decides the mode; Headphones only from the ini)", (const void *)t, g_opCount[0]);
        return;
    }
    if (t == (DWORD *)0x654CC0) {  // no Menu Font copy: our own copy (the stock table has no terminator: by count)
        memcpy(g_rowsSnd1, t, 7 * 7 * 4);
        g_rowsSnd1[7 * 7] = 0;
        t = g_rowsSnd1;
        g_opTable[0] = t;
        r = t + 5 * 7;
    }
    r[0] = (DWORD)(ULONG_PTR)SndRowIn;
    r[1] = (DWORD)(ULONG_PTR)SndModeGet;
    r[3] = (DWORD)(ULONG_PTR)g_sndModeIds;
    r[4] = SND_MODE_N;
    r[6] = (DWORD)(ULONG_PTR)SndRowDesc;
    g_sndRowOn = 1;
    g_sndMenu = 0;  // v3.54 OL34: no Enter (PLAN section 6: the Sound page is top page 3, never a hidden page)
    SndTextsDynamic();
    LogV("sound: Options > Display > Sound Mode: Mono / Stereo / Headphones / Surround (3D)%s",
         g_sndPageBuilt ? "; the Sound page (Stereo Width, Room Reverb, Night Mode) is top page 3" : " (no Sound page)");
}
static int SndMenuOn(void) { return g_sndMenu; }
static void SndSnapshot(void)
{
    g_snapSndMode = SndModeGet(), g_snapSndWidth = g_sndWidth, g_snapSndReverb = g_sndReverb, g_snapSndNight = g_sndNight;
    g_snapSndBg = g_sndBg;  // v3.56 SD356
    g_snapSndVoice = g_sndVoice;  // v3.73 P1
    SdvSnapshot();  // v3.60 SD360
}
static int SndChanged(void)
{
    return g_snapOn && g_sndRowOn && (SndModeGet() != g_snapSndMode || g_sndWidth != g_snapSndWidth || g_sndReverb != g_snapSndReverb ||
                                      g_sndNight != g_snapSndNight || g_sndBg != g_snapSndBg || g_sndVoice != g_snapSndVoice || SdvChanged());  // v3.56 SD356: + Background  // v3.60 SD360: + Audio Device  // v3.73 P1: + Voice Volume
}
static int SndRowChanged(int row)  // Option 1's row 5; -1 = not ours
{
    if (!g_sndRowOn || row != 5) return -1;
    return g_snapOn && SndModeGet() != g_snapSndMode;
}
static int SndPageRowChanged(int row)
{
    if (!g_snapOn) return 0;
    return row == 0 ? g_sndWidth != g_snapSndWidth : row == 1 ? g_sndReverb != g_snapSndReverb : row == 2 ? g_sndNight != g_snapSndNight
         : row == 3 ? g_sndBg != g_snapSndBg : row == 4 ? SdvChanged() : row == 5 ? g_sndVoice != g_snapSndVoice : 0;  // v3.56 SD356: row 3 Background  // v3.60 SD360: row 4 Audio Device  // v3.73 P1: row 5 Voice Volume
}
// DiscardOwn ("No" at "Do you want to change the options?", after the game copied its backup back and ran 0x524320, which
// does not apply Sound): the rows back to how Options opened, and the engine to the Sound byte the backup holds
static void SndDiscard(void)
{
    if (!g_sndOn) return;
    if (g_sndRowOn && g_snapSndMode >= 0 && SndModeGet() != g_snapSndMode) SndSetMode((int)g_snapSndMode, "Options discarded");
    if (g_sndWidth != g_snapSndWidth) SndSetWidth((int)g_snapSndWidth, "Options discarded");
    if (g_sndReverb != g_snapSndReverb) SndSetReverb((int)g_snapSndReverb, "Options discarded");
    if (g_sndNight != g_snapSndNight) SndSetNight((int)g_snapSndNight, "Options discarded");
    if (g_sndBg != g_snapSndBg) SndSetBg((int)g_snapSndBg, "Options discarded");  // v3.56 SD356
    if (g_sndVoice != g_snapSndVoice) SndSetVoice((int)g_snapSndVoice, "Options discarded");  // v3.73 P1
    SdvDiscard();  // v3.60 SD360: Audio Device back (the sound moves back too)
    if (SND_BYTE <= 2 && SND_CACHE != SND_BYTE) {
        Log("sound: Options discarded: the engine back to Sound %d (it kept %d, the last value passed over)", SND_BYTE, SND_CACHE);
        SND_APPLY(SND_BYTE);
    }
}
