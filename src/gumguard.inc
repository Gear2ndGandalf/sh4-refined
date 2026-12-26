// ================================================================ v3.90 GUM: the Gum Head crash guard
// A Gum Head that hears the group's call (its AI state 0x0D, 0x49B650) keeps a pointer to the monster that called (its own
// work +0xA4) for several seconds. When that monster is removed meanwhile (0x553AA0 zeroes its task slot), the state's last
// step (0x49B812) still asks for its position (0x45C3C0) without a test and the game crashes: at 0x45C3C4 (reads 0x408) when it
// went during an earlier step (the look code 0x4945F0 has set the pointer to 0 by then), at 0x466278 (reads 0x10: a zeroed slot has
// no work block) when it goes during the last one. A body that lies there is no missing caller. [code: GOG v7, md5 15a85581]
//   0x49B70A  `mov [ebx+0xA4],eax` (6 bytes), the caller looked up for the call just heard: the store stays; no caller = the
//             state's own "no call" way out (0x49B6DA: AI state 9). There esp is 7 pushed words above the frame of 0x49B6DA.
//   0x45C3C0  the position getter (14 bytes; one stack argument, result in eax, the caller pops): no actor, or an actor
//             without its work block = where the player stands (0x10A1B70, slot 0 of the block the game's monsters aim by,
//             0x46B1D0). Only eax and the flags change, as in the game's own code.
// Both places or none; Playable Eileen's own guard goes first (gumguard_sim.h). Hidden [Fixes] GumHeadGuard=0: as v3.89.
// Included after rzmon.inc (RmPeHook; RmGumGuard asks GgState). Test: test\gumguard_test.c runs the game's own code.
#include "gumguard_sim.h"

static int g_ggDecision = GGD_WAIT;      // GGD_*
static int g_ggIn;                       // Refined's hooks are in (rzmon.inc's line reads it)
static volatile DWORD g_ggHit[GG_N];     // game thread: calls without a caller, positions of a missing actor
static const DWORD g_ggGoOn = 0x49B710, g_ggNoCall = 0x49B6DA;

static __declspec(naked) void hkGgPoster(void)  // jmp from 0x49B70A; eax = the caller or 0, ebx = the Gum Head's own work
{
    __asm {
        mov dword ptr [ebx + 0A4h], eax
        test eax, eax
        jz none
        jmp dword ptr [g_ggGoOn]
    none:
        inc dword ptr [g_ggHit + 0]
        add esp, 1Ch
        jmp dword ptr [g_ggNoCall]
    }
}
static __declspec(naked) void hkGgActor(void)  // jmp from 0x45C3C0; [esp+4] = the actor; ecx and edx stay as they are
{
    __asm {
        mov eax, dword ptr [esp + 4]
        test eax, eax
        jz none
        mov eax, dword ptr [eax + 408h]
        test eax, eax
        jz none
        add eax, 10h
        ret
    none:
        inc dword ptr [g_ggHit + 4]
        mov eax, 10A1B70h
        ret
    }
}

// Init (first = 0) and, when the decision waits for Playable Eileen, the first frame (first = 1)
static void GgInstall(int first)
{
    static const Site kStock[] = {
        { 0x49B703, { 0 }, 24, "2fa49c2c80810e67838356b282e86374" },  // the lookup, the store, the 7 words popped
        { 0x49B6DA, { 0 }, 18, "62d7adcc36dcfbb8b6702da91f89dc33" },  // the "no call" way out
        { 0x45C3C0, { 0 }, 14, "9090ddf58b5426ccb394a3181dc44c0c" },  // the position getter, whole
    };
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    const int on = GetPrivateProfileIntA("Fixes", "GumHeadGuard", 1, g_iniPath) != 0;
    int kind[GG_N] = { GGK_OTHER, GGK_OTHER }, write[GG_N] = { 0, 0 }, pe = 0;
    BYTE was[GG_N][10];
    __try {
        pe = ds && HasExport(ds, "SH4PE_Patches");
        kind[GG_POSTER] = RmPeHook(0x49B70A) ? GGK_HERS : GGK_STOCK;
        kind[GG_ACTOR] = RmPeHook(0x45C3C0) ? GGK_HERS : GGK_STOCK;
        if (on && (!pe || first)) {  // (else nothing is written now: no byte check to count)
            if (kind[GG_POSTER] == GGK_STOCK && (!SiteOk(&kStock[0]) || !SiteOk(&kStock[1]))) kind[GG_POSTER] = GGK_OTHER;
            if (kind[GG_ACTOR] == GGK_STOCK && !SiteOk(&kStock[2])) kind[GG_ACTOR] = GGK_OTHER;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        kind[GG_POSTER] = kind[GG_ACTOR] = GGK_OTHER;
    }
    g_ggDecision = GgDecide(kind, on, pe, first, write);
    switch (g_ggDecision) {
    case GGD_OURS:
        memcpy(was[GG_POSTER], (const void *)0x49B70A, 6);
        memcpy(was[GG_ACTOR], (const void *)0x45C3C0, 10);
        g_ggIn = (!write[GG_ACTOR] || PokeBranch(0x45C3C0, 0xE9, hkGgActor, 10)) &&
                 (!write[GG_POSTER] || PokeBranch(0x49B70A, 0xE9, hkGgPoster, 6));
        if (!g_ggIn) {  // both or none
            if (write[GG_POSTER]) Poke(0x49B70A, was[GG_POSTER], 6);
            if (write[GG_ACTOR]) Poke(0x45C3C0, was[GG_ACTOR], 10);
        }
        if (g_ggIn)
            Log("gum head guard: in (0049B70A %s, 0045C3C0 %s): a Gum Head that follows the call of a monster that is gone no longer "
                "crashes the game; hidden [Fixes] GumHeadGuard=0 turns it off", write[GG_POSTER] ? "Refined's" : "Playable Eileen's",
                write[GG_ACTOR] ? "Refined's" : "Playable Eileen's");
        else
            LogAnomaly("install", "gum head guard: 0049B70A / 0045C3C0 could not be written: both are as before, Gum Heads stay out of "
                       "the Randomizer");
        break;
    case GGD_HERS:
        Log("gum head guard: Playable Eileen's own (0049B70A, 0045C3C0): Refined leaves both places alone");
        break;
    case GGD_WAIT:
        Log("gum head guard: Playable Eileen is loaded, her own guard may still come: decided at the first frame");
        break;
    case GGD_FOREIGN:
        Log("gum head guard: NOT in: %s is not the GOG v7 code (0049B70A %02X %02X, 0045C3C0 %02X %02X; another mod?): nothing "
            "written, Gum Heads stay out of the Randomizer", kind[GG_POSTER] != GGK_OTHER ? "0045C3C0" : kind[GG_ACTOR] != GGK_OTHER ?
            "0049B70A" : "0049B70A and 0045C3C0", *(const BYTE *)0x49B70A, *(const BYTE *)0x49B70B, *(const BYTE *)0x45C3C0,
            *(const BYTE *)0x45C3C1);
        break;
    default:
        Log("gum head guard: off ([Fixes] GumHeadGuard=0): the game's own code, Gum Heads stay out of the Randomizer");
    }
}
// rzmon.inc RmGumGuard (game thread: a room load, the menu): 1 / 0, -1 = not decided yet. Without the frame-end hook the late
// decision is made here: Init has returned, and no code of the game runs before every DllMain has.
static int GgState(void)
{
    if (g_ggDecision == GGD_WAIT && !g_initJournalOn) GgInstall(1);
    return GgSafe(g_ggDecision, g_ggIn);
}
// FrameEndC (game thread): the late decision, and what the hooks caught
static void GgFrameTick(void)
{
    static DWORD s_said, s_last;
    static volatile LONG s_q;
    const DWORD a = g_ggHit[GG_POSTER], b = g_ggHit[GG_ACTOR], now = GetTickCount();
    if (g_ggDecision == GGD_WAIT) GgInstall(1);
    if (!GgSayNow(a + b, s_said, now, s_last)) return;
    s_said = a + b, s_last = now;
    if (LogQuota(&s_q, 60))
        Log("gum head guard: %lu call(s) without a caller, %lu position(s) of a monster that is gone (the player's instead): the "
            "stock game crashes there", a, b);
}
