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
// v3.84 OB: Seen in Visions ([Gameplay] ObscureReveal Hidden / Shown / Ghostly, default Shown; grey while Obscure Victims is
// Off): ObState(task) = SHOW / HIDE / GHOST (obscure_sim.h ObStateDecide). While the Otherworld Lens is alive or Spirit
// Vision is the filter, Shown draws an obscured victim exactly as Obscure Off (the Lens' veil then decides), Ghostly draws
// its body faint through 0x45C880 (veil_draw.inc VlGhostDraw) with the glow / aura at 35 % and nothing else. Hidden = v3.83.
#include "obscure_sim.h"
static volatile LONG g_obOn;            // [Gameplay] ObscureVictims (the row; default Off)
static volatile LONG g_obRev = OBR_DEFAULT;  // v3.84 OB: [Gameplay] ObscureReveal (Seen in Visions; default Shown)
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
    IniStr("Gameplay", "ObscureReveal", b, sizeof b);  // v3.84 OB: Seen in Visions (a missing key reads Shown)
    g_obRev = ObRevealOfText(b, &known);
    if (!known && b[0]) Log("obscure victims: [Gameplay] ObscureReveal=%s is not Hidden, Shown or Ghostly: Shown", b);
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
    if (!ObOn() || (ULONG_PTR)task < 0x10000 || PaIsMe(task)) return 0;  // v3.102.0 PLAYAS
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
// ---- v3.84 OB: Seen in Visions ([Gameplay] ObscureReveal Hidden / Shown / Ghostly, default Shown; obscure_sim.h ObStateDecide)
typedef char ObFxfFit[FXF_NV == OB_FXF_NV && FXF_NVMONO == OB_FXF_NVMONO && FXF_THERMAL == OB_FXF_THERMAL && FXF_GHOST == OB_FXF_GHOST &&
                      FXF_IRFILM == OB_FXF_IRFILM && FXF_SKETCH == OB_FXF_SKETCH ? 1 : -1];
static int VeOn(void);                  // veil_draw.inc (the Otherworld Lens is alive)
static LONG g_obRevSnap;
static volatile LONG g_obGhostFail;     // the see-through draw faulted (or is not stock): Ghostly = Hidden
static DWORD g_obRevIds[OBR_N], g_obRevLine[OBR_N], g_obRevGrey;
static int g_obRevIdsMade;
static const char *const kObRevName[OBR_N] = { "Hidden", "Shown", "Ghostly" };
static int ObRevGet(void) { if (!g_obRead) ObReadIni(); return (unsigned)g_obRev < OBR_N ? (int)g_obRev : OBR_DEFAULT; }
static void ObGhostFailNow(const char *why)
{
    if (InterlockedExchange(&g_obGhostFail, 1)) return;
    Log("obscure victims: Seen in Visions Ghostly: %s: obscured victims stay hidden instead (this session)", why);
}
// the state every obscured victim takes this frame (the row, the Lens, the filter, the see-through draw)
static int ObRevealState(void)
{
    const int rev = ObRevGet();
    int f, fc, ghostOk;
    if (rev == OBR_HIDDEN) return OBS_HIDE;
    f = g_fxOn ? g_fx[FX_FILTER] : FXF_NONE;
    fc = ObFilterClass(f, g_thermHooks && GvEdgesOk());
    ghostOk = g_fiReady && !g_obGhostFail;
    if (rev == OBR_GHOSTLY && !ghostOk && !g_obGhostFail) ObGhostFailNow("the game's see-through draw 0x45C880 is not stock");
    return ObStateDecide(1, rev, VeOn(), fc, ghostOk);
}
// OBS_SHOW / OBS_HIDE / OBS_GHOST for this task's draw and cues
static int ObState(const void *task) { return ObHides(task) ? ObRevealState() : OBS_SHOW; }
static int __cdecl ObTrailSkip(const BYTE *task) { return ObState(task) != OBS_SHOW; }  // v3.84 OB: the trail only with Shown's reveal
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
    else Log("obscure victims: trail hook 00482D82 in place; Obscure Victims %s; Seen in Visions %s", kObName[ObGetRaw()], kObRevName[ObRevGet()]);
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
static void ObRevSnapshot(void);
static int ObRevRowChanged(void);
static void ObRevDiscard(void);
static void ObSnapshot(void) { g_obSnap = ObGetRaw(); ObRevSnapshot(); }              // ResetPages (v3.84 OB: + Seen in Visions)
static int ObRowChanged(void) { return g_snapOn && ObGetRaw() != g_obSnap; }          // layout.inc OlSrcChanged
static int ObChanged(void) { return ObRowChanged() || ObRevRowChanged(); }            // PadChanged (v3.84 OB: + Seen in Visions)
static void ObDiscard(void)  // DiscardOwn ("No"; v3.84 OB: + Seen in Visions)
{
    if (g_snapOn && ObGetRaw() != g_obSnap) ObSet((int)g_obSnap, "Options: No at the exit");
    ObRevDiscard();
}

// ---- v3.84 OB: the Seen in Visions row (under Obscure Victims; grey while Obscure Victims is Off: inert, a press buzzes,
// the line says "Needs Obscure Victims on."; look.inc LkRowGrey asks ObLkGrey)
static void ObRevSet(int v, const char *from)
{
    const int was = ObRevGet();
    if (v < 0 || v >= OBR_N || v == was) return;
    InterlockedExchange(&g_obRev, v);
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "ObscureReveal", kObRevName[v], g_iniPath)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5))
            Log("obscure victims: ObscureReveal %s (%s) applies now but could not be saved in SH4Refined.ini (error %lu)", kObRevName[v], from, GetLastError());
    } else {
        Log("obscure victims: ObscureReveal %s (was %s; %s)", kObRevName[v], kObRevName[was], from);
    }
}
static void ObRevIdsMake(void)
{
    if (g_obRevIdsMade) return;
    g_obRevIds[OBR_HIDDEN] = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_V_HIDDEN);
    g_obRevIds[OBR_SHOWN] = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_V_SHOWN);
    g_obRevIds[OBR_GHOSTLY] = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_V_GHOSTLY);
    g_obRevLine[OBR_HIDDEN] = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_VD_HIDDEN);
    g_obRevLine[OBR_SHOWN] = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_VD_SHOWN);
    g_obRevLine[OBR_GHOSTLY] = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_VD_GHOSTLY);
    g_obRevGrey = (DWORD)Ol4Add(OLW_ENEMIES_SEEN_IN_VISIONS_GREY);
    g_obRevIdsMade = 1;
}
static int __cdecl ObRevRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!ObGetRaw()) return GreyRowBuzz();  // grey while Obscure Victims is Off
    v = StepValue(ObRevGet(), OBR_N);
    if (v >= 0) ObRevSet(v, "Options");
    return 0;
}
static int __cdecl ObRevRowGet(void) { return ObRevGet(); }
static int __cdecl ObRevRowDesc(void) { ObRevIdsMake(); return (int)(ObGetRaw() ? g_obRevLine[ObRevGet()] : g_obRevGrey); }
static void ObRevFillRow(DWORD *r, int label)  // layout.inc OlSrcNew
{
    ObRevIdsMake();
    FillRow(r, ObRevRowIn, ObRevRowGet, g_obRevIds, OBR_N, label, ObRevRowDesc);
}
static int ObLkGrey(int page, int row)  // look.inc LkRowGrey: Seen in Visions while Obscure Victims is Off
{
    if (ObGetRaw() || (unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    return g_lpTable[page][7 * row] == (DWORD)(ULONG_PTR)ObRevRowIn;
}
static void ObRevSnapshot(void) { g_obRevSnap = ObRevGet(); }                         // ResetPages
static int ObRevRowChanged(void) { return g_snapOn && ObRevGet() != g_obRevSnap; }    // layout.inc OlSrcChanged
static void ObRevDiscard(void) { if (g_snapOn && ObRevGet() != g_obRevSnap) ObRevSet((int)g_obRevSnap, "Options: No at the exit"); }
