// ================================================================ v3.102.0 VOX: Voice Volume rules the cutscenes and films
// The user, 2026-12-28: "Voice volume should affect our in-cutscene voices too. Not SFX volume."
// A cutscene has one sound track (speech, music and noises in one), a film too, so the whole track goes with Voice Volume.
// What the game does: a scene's stream, and every stream sound from 30000 up, gets [0x13CDBD8] x its own fade; that volume is only
// ever set together with Music Volume, to the same value (0x56D3A0). SFX Volume never had a part in it. A film gets Music Volume
// twice (0x521110 -> 0x56C960). Default options: Music Volume 10 of 10 = 1.0, so "as loud as today" is 1.0.
// What is done: where the game reads [0x13CDBD8] for a cutscene's sound (sound_sim.h SndIsSceneSound) it reads 1.0 instead; every
// other sound reads the game's own value. Voice Volume is then taken off at the streams' volume call as for the streams with speech
// alone (sound.inc SndVoiceStrAdj), so a moved slider is heard at once, or when the scene goes on after a pause. The game's
// variable is never written.
// Playable Eileen: MuteHenryVoice and the fades of her own endings go through 0x568B00 and 0x56C4D0, so they stay on top; her
// films and the scenes behind them keep the same loudness (both at Voice Volume once).
// Sites (byte-checked, all or nothing with rollback, listed in SH4WM_Patches; none is one of Playable Eileen's):
//   0x56C4D0 (7: fld [13CDBD8]; ret -> jmp)          the getter: the scene stream's sound (0x568B00 each frame, Playable Eileen)
//   0x56877F (5: call 56C4D0 -> call)                a scene stream's start: its sound is in edi
//   0x56CF43 / 0x56D1BD (6: fld [13CDBD8])           a stream's start / its volume, sounds below 10000: esi = the sound
//   0x56CFEE / 0x56D265 (6: fmul [13CDBD8])          the same for sounds from 30000 up (x the master volume, kept)
//   0x412DCD (5: call 521110 -> call), its own group  the film's volume, each frame
// Without the streams' hook (0x40B5E7) or with other code at a site nothing of this is in: v3.94.0's rule (speech alone).
#define SND_SCENE_VOL ((const float *)0x13CDBD8)
#define SND_FILM_ID (*(volatile int *)0xECB1A8)
static const float kSndFull = 1.0f;
static int g_sndFilmOn;

static const float *__cdecl SndSceneVolP(int sound)  // integers only: the sites hold x87 state
{
    return SndIsSceneSound(sound) ? &kSndFull : SND_SCENE_VOL;
}
static const float *__cdecl SndSceneNowP(void)  // the sound of the scene stream ([13D6760] = there is one, [13D6768] = which of the two)
{
    const unsigned st = *(volatile unsigned *)0x13D6768;
    return SndSceneVolP(*(volatile int *)0x13D6760 && st < 2 ? *(volatile int *)(ULONG_PTR)(0x13CD798 + st * 0x50) : 0);
}
#define SND_SCENE_STUB(name, reg, op)  \
static __declspec(naked) void name(void)  \
{  \
    __asm push eax  \
    __asm push ecx  \
    __asm push edx  \
    __asm push reg  \
    __asm call SndSceneVolP  \
    __asm add esp, 4  \
    __asm op dword ptr [eax]  \
    __asm pop edx  \
    __asm pop ecx  \
    __asm pop eax  \
    __asm ret  \
}
SND_SCENE_STUB(hkSndSceneStart, edi, fld)  // 56877F
SND_SCENE_STUB(hkSndSceneFld, esi, fld)    // 56CF43, 56D1BD
SND_SCENE_STUB(hkSndSceneFmul, esi, fmul)  // 56CFEE, 56D265
static __declspec(naked) void hkSndSceneGet(void)  // 56C4D0 (jmp)
{
    __asm {
        push eax
        push ecx
        push edx
        call SndSceneNowP
        fld dword ptr [eax]
        pop edx
        pop ecx
        pop eax
        ret
    }
}
// 412DCD: was MovieFadeVolume 0x521110(fading, level): fading = the film is being faded out, level 0 .. 1
static void __cdecl SndFilmVolume(int fading, float level)
{
    const int film = SND_FILM_ID;
    int tenths, db;
    static int last = -1;
    if (!SndFilmRuled(film)) {  // music alone: the game's own (Music Volume)
        ((void(__cdecl *)(int, float))0x521110)(fading, level);
        return;
    }
    tenths = ((const int *)0x69CA18)[SndFilmStep(fading, level)];
    db = SndFilmDb(tenths, (int)g_sndVoice);
    if (g_sndVoiceTrace && film != last) Log("sound: voice trace: film %d: dB %d -> %d", film, tenths * 10, db);
    last = film;
    ((void(__cdecl *)(void *, long))0x413130)(*(void *volatile *)0xECB1AC, db);  // the film's own volume call (it asks for a sound device)
}

static void SndSceneInstall(void)
{
    static const BYTE kGet[7] = { 0xD9, 0x05, 0xD8, 0xDB, 0x3C, 0x01, 0xC3 }, kStart[5] = { 0xE8, 0x4C, 0x3D, 0x00, 0x00 };
    static const BYTE kFmul[6] = { 0xD8, 0x0D, 0xD8, 0xDB, 0x3C, 0x01 }, kFilm[5] = { 0xE8, 0x3E, 0xE3, 0x10, 0x00 };
    static const Site kAround[5] = {  // what the stubs read is what the code around them uses (checked, never written)
        { 0x56876F, { 0x8B, 0x7D, 0x08 }, 3 },                                            // edi = the sound
        { 0x568B00, { 0xA1, 0x60, 0x67, 0x3D, 0x01 }, 5 },                                // there is a scene stream
        { 0x5688A0, { 0xA1, 0x68, 0x67, 0x3D, 0x01 }, 5 },                                // which one
        { 0x56CF37, { 0x8B, 0x75, 0x08, 0x81, 0xFE, 0x10, 0x27, 0x00, 0x00 }, 9 },        // esi = the sound, below 10000?
        { 0x56D1AF, { 0x8B, 0xB0, 0x98, 0xD7, 0x3C, 0x01, 0x81, 0xFE, 0x10, 0x27, 0x00, 0x00 }, 12 },  // esi = the stream record's sound
    };
    static const Site kFilmAround[3] = {
        { 0x521131, { 0xE8, 0x2A, 0xB8, 0x04, 0x00 }, 5 },                                // 521110 -> 56C960 (the table)
        { 0x56C98D, { 0x8B, 0x04, 0x85, 0x18, 0xCA, 0x69, 0x00 }, 7 },                    // the table 69CA18
        { 0x413130, { 0xA1, 0xD8, 0x18, 0x60, 0x00, 0x85, 0xC0, 0x74, 0x12 }, 9 },        // the film's volume call
    };
    SndPatch p[6];
    int i, ok = g_sndVolOn && g_sndVoiceStrOk;
    for (i = 0; ok && i < 5; ++i) ok = SiteOk(&kAround[i]);
    if (ok) {
        SndCall(&p[0], 0x56C4D0, 0xE9, hkSndSceneGet, 7, kGet);
        SndCall(&p[1], 0x56877F, 0xE8, hkSndSceneStart, 5, kStart);
        SndCall(&p[2], 0x56CF43, 0xE8, hkSndSceneFld, 6, kGet);
        SndCall(&p[3], 0x56D1BD, 0xE8, hkSndSceneFld, 6, kGet);
        SndCall(&p[4], 0x56CFEE, 0xE8, hkSndSceneFmul, 6, kFmul);
        SndCall(&p[5], 0x56D265, 0xE8, hkSndSceneFmul, 6, kFmul);
        g_sndSceneOn = SndApplySet(p, 6, "Voice Volume: the cutscenes (0056C4D0, 0056877F, 0056CF43, 0056D1BD, 0056CFEE, 0056D265)");
    }
    for (i = 0, ok = 1; ok && i < 3; ++i) ok = SiteOk(&kFilmAround[i]);
    if (ok) {
        SndCall(&p[0], 0x412DCD, 0xE8, SndFilmVolume, 5, kFilm);
        g_sndFilmOn = SndApplySet(p, 1, "Voice Volume: the films (00412DCD)");
    }
    Log("sound: Voice Volume: cutscenes %s, films %s", g_sndSceneOn ? "in (Music Volume no longer lowers them)" : "NOT IN: they stay with Music Volume",
        g_sndFilmOn ? "in" : "NOT IN: they stay with Music Volume");
}
