// obscure.inc - v3.83 OV: Gameplay > Enemies > Obscure Victims ([Gameplay] ObscureVictims, Off / On, default Off). Included at
// the top of veil_draw.inc (it needs screenfx.inc's ThermClassify / GVK_ACTOR; veil_draw.inc's six cues call ObHides).
// On: every victim ghost (types 0x0B..0x0F: victims, Cynthia, Jasper, Andrew, Richard) and the arriving placeholder (0x486030)
// is unseen at any distance and in any AI state, in play and the pause (a cut-scene draws them as the game does): the body
// (VlDraw skips the draw and ThermDrawC's collectors, so no Spirit / Night glow entry, no lens bulge, no After Shock copy, no
// preview copy), the shadow, Jasper's flames, the health bar, the glow and the vein aura (the veil's cues forced to 0), and the
// bone trail (0x482D82, the shared ghost draw 0x482D60 that 0B / 0C / 0D and, through 0x4AD280, Andrew 0E / Richard 0F call).
// Kept: sounds, grabs, damage, the game's wall portals (other tasks), Room 302 hauntings, event actors.
// Off (or any fault): ObHides answers 0 first thing, so every caller runs exactly as v3.82.1; the trail hook forwards to the
// stock call. The decision is obscure_sim.h ObHideDecide (test\obscure_sim_test.c). Every game read is inside __try; a fault
// turns the option off for the session (ghosts drawn as the game draws them, logged once).
#include "obscure_sim.h"
static volatile LONG g_obOn;            // [Gameplay] ObscureVictims (the row; default Off)
static LONG g_obSnap;                   // its value as Options opened
static int g_obRead;
static volatile LONG g_obFail;          // a fault: off for the session
static int g_obTrailHook;               // 0x482D82 redirected
static volatile LONG g_obHid;           // draws skipped (the first-use line)
static DWORD g_obIds[2], g_obLine[2], g_obRowD;
static int g_obIdsMade;
static const char *const kObName[2] = { "Off", "On" };
static const DWORD g_fnObTrail = 0x4782D0;  // the trail pool's draw (cdecl, one argument: the pool)

static void ObReadIni(void)  // gameplay.inc is not ours: read once, lazily, by the first getter or the snapshot
{
    char b[32];
    int known;
    IniStr("Gameplay", "ObscureVictims", b, sizeof b);
    g_obOn = ObOfText(b, &known);
    if (!known && b[0]) Log("obscure victims: [Gameplay] ObscureVictims=%s is not Off or On: Off", b);
    g_obRead = 1;
}
static int ObGetRaw(void) { if (!g_obRead) ObReadIni(); return g_obOn ? 1 : 0; }  // the row's value (a fault does not change it)
static int ObOn(void)
{
    if (!g_obRead) ObReadIni();
    return g_obOn && !g_obFail;
}
static void ObFailNow(const char *where, DWORD code)
{
    if (InterlockedExchange(&g_obFail, 1)) return;
    Log("obscure victims: a fault in %s (code %08lX): off for this session (victims are drawn as the game draws them)", where, code);
    LogAnomaly("obscure victims", "a fault in %s (code %08lX): off for the session", where, code);
}
// 1 = this task's draw and every cue of it are hidden (the row On, play / pause, a victim ghost or the placeholder)
static int ObHides(const void *taskV)
{
    const BYTE *task = (const BYTE *)taskV;
    if (!ObOn() || (ULONG_PTR)task < 0x10000) return 0;
    __try {
        const int phase = *(volatile int *)0xFD5C20;
        const DWORD fn = *(const DWORD *)(task + 0x404);
        const int type = *(const short *)(task + 0x414);
        const BYTE *w;
        int kind = 0, cls, wok;
        if (!ObVictimType(type) || (phase != 0 && phase != 2)) return 0;  // (the cheap tests first; ObHideDecide repeats them)
        w = *(const BYTE *const *)(task + 0x408);
        wok = (ULONG_PTR)w >= 0x10000 && *(const short *)(w + 0x20) == type;
        cls = fn == 0x486030 ? 2 : ThermClassify(task, 0, &kind, NULL);
        if (ObHideDecide(1, phase, type, wok, cls, kind == GVK_ACTOR, fn == 0x486030)) {
            if (InterlockedIncrement(&g_obHid) == 1)
                Log("obscure victims: on: victim ghosts unseen at any distance (body, shadow, flames, trail, bar, glows); "
                    "cut-scenes as the game draws them; trail hook %s", g_obTrailHook ? "in place" : "not in place (trails stay)");
            return 1;
        }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ObFailNow("the ghost read", GetExceptionCode());
        return 0;
    }
}
static int __cdecl ObTrailSkip(const BYTE *task) { return ObHides(task); }
static __declspec(naked) void hkObTrail(void)  // 482D82: was `call 4782D0` (edi = the task; [esp+4] = the trail pool; cdecl: the caller pops)
{
    __asm {
        pushad
        push edi
        call ObTrailSkip
        add esp, 4
        mov [esp + 1Ch], eax     // the result into the saved eax (4782D0 reads only its stack argument; the caller ignores eax)
        popad
        test eax, eax
        jnz skip
        jmp dword ptr [g_fnObTrail]
    skip:
        ret
    }
}
// sh4windowmod.c after ScreenFxInstall: the trail site, byte-checked (Playable Eileen does not hook 0x482D82; s21's answer)
static void ObInstall(void)
{
    static const Site kTrail = { 0x482D7E, { 0x8B, 0x46, 0x4C, 0x50, 0xE8, 0x49, 0x55, 0xFF, 0xFF, 0x83, 0xC4, 0x04 }, 12 };  // mov eax,[esi+4Ch]; push eax; call 4782D0; add esp,4
    static const Site kCallee = { 0x4782D0, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x48, 0x56, 0x57, 0x8B, 0x7D, 0x08 }, 14 };
    static const Site kFn = { 0x482D60, { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C }, 6 };  // push esi; push edi; mov edi,[esp+0Ch] (edi = the task)
    ObReadIni();  // (here, not lazily on the game thread's first draw)
    if (!SiteOk(&kTrail) || !SiteOk(&kCallee) || !SiteOk(&kFn)) {
        Log("obscure victims: 00482D82 is not stock (another mod?): not patched; Obscure Victims hides everything but the bone trail");
        return;
    }
    g_obTrailHook = PokeBranch(0x482D82, 0xE8, hkObTrail, 5);
    if (!g_obTrailHook) Log("obscure victims: 00482D82 could not be written: Obscure Victims hides everything but the bone trail");
    else Log("obscure victims: trail hook 00482D82 in place; Obscure Victims %s", kObName[ObGetRaw()]);
}

// ---- the row (as fxrows.inc: built by layout.inc OlSrcNew, the key written at once, "No" at the exit puts it back)
static void ObSet(int v, const char *from)
{
    const int was = ObGetRaw();
    if (v < 0 || v > 1 || v == was) return;
    InterlockedExchange(&g_obOn, v);
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "ObscureVictims", kObName[v], g_iniPath)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5))
            Log("obscure victims: ObscureVictims %s (%s) applies now but could not be saved in SH4Refined.ini (error %lu)", kObName[v], from, GetLastError());
    } else {
        Log("obscure victims: ObscureVictims %s (was %s; %s)%s", kObName[v], kObName[was], from, g_obFail ? " (off for this session after a fault)" : "");
    }
}
static void ObIdsMake(void)
{
    if (g_obIdsMade) return;
    g_obRowD = (DWORD)Ol4Add(OLW_ENEMIES_OBSCURE_VICTIMS_D);
    g_obIds[0] = (DWORD)Ol4Add(OLW_ENEMIES_OBSCURE_VICTIMS_V_OFF);
    g_obIds[1] = (DWORD)Ol4Add(OLW_ENEMIES_OBSCURE_VICTIMS_V_ON);
    g_obLine[0] = (DWORD)Ol4Add(OLW_ENEMIES_OBSCURE_VICTIMS_VD_OFF);
    g_obLine[1] = (DWORD)Ol4Add(OLW_ENEMIES_OBSCURE_VICTIMS_VD_ON);
    g_obIdsMade = 1;
}
static int __cdecl ObRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    v = StepValue(ObGetRaw(), 2);
    if (v >= 0) ObSet(v, "Options");
    return 0;
}
static int __cdecl ObRowGet(void) { return ObGetRaw(); }
static int __cdecl ObRowDesc(void) { ObIdsMake(); return (int)g_obLine[ObGetRaw()]; }
static void ObFillRow(DWORD *r, int label)  // layout.inc OlSrcNew
{
    ObIdsMake();
    FillRow(r, ObRowIn, ObRowGet, g_obIds, 2, label, ObRowDesc);
}
static void ObSnapshot(void) { g_obSnap = ObGetRaw(); }                               // ResetPages
static int ObRowChanged(void) { return g_snapOn && ObGetRaw() != g_obSnap; }          // layout.inc OlSrcChanged
static int ObChanged(void) { return ObRowChanged(); }                                 // PadChanged
static void ObDiscard(void) { if (g_snapOn && ObGetRaw() != g_obSnap) ObSet((int)g_obSnap, "Options: No at the exit"); }  // DiscardOwn ("No")
