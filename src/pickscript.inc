// ================================================================ v3.67 WP367: the pickup scripts of five weapons
// staging\v367_weapons\RESEARCH.md (sections 1 and 5, step 1) and BUILD_NOTES.md. Included by sh4windowmod.c right
// before randomizer.inc (after gameplay.inc: GpBranch / GpApplyAll; after SiteOk / Poke). GOG v7 VAs.
//
// ItemGetPickupScript 0x4F4790 (50 bytes; one caller, EventTaskInit 0x4D0500, for every item pickup without an event
// record of its own: the plain spots, Supply Drops, every dynamic pickup) looks the item up in gItemScriptTable 0x62DD18
// (40 rows) and answers gItemScriptDefault 0x618C60 (a Holy Candle's script) for any other id. The table has no row for
// Richard's Revolver, the Spade, the Rusty Axe, the Pickaxe of Despair and the Chainsaw, so such a pickup would offer and
// give a Holy Candle: their Item Types plain spots and Supply Weights rows were grey. Each has its own stock bank-1 pickup
// script (its 2:1 Subway / 5:13 / 5:14 / 3:11 spots run it), rando_sim.h kRzHookScripts.
//
// At start-up (GameplayInstall, before RzInit reads the answers into the weapon table) the function's 50 bytes are checked
// by length + MD5 (stockhash_sim.h: no exe byte in the source) and, for each of the five, RzHookScriptOk on the running
// .data (the table has no row for it; the script is the stock shape and gives it). The verified ones go into g_psScript;
// then the entry becomes `jmp hkPsScript; nop` (6 bytes, a GpApplyAll set of one, rolled back on a failed write). The
// stub answers an id of g_psScript with its script and sends every other id to the stock lookup unchanged: ecx = the
// item and eax = 0, then the loop at 0x4F47A0 (exactly what the 6 replaced bytes did). Always in, no setting: no stock
// pickup changes. Fail closed: a function check that fails = no hook; a script that fails = that id unanswered; either way
// those weapons keep "no pickup script" (they never drop, a plain spot never takes them; their weapon spots keep their
// own records as in v3.66).
#include "rando_sim.h"  // (include-guarded: randomizer.inc includes it too)

#define PS_FN 0x4F4790u    // ItemGetPickupScript
#define PS_BACK 0x4F47A0u  // its lookup loop (ecx = the item, eax = the row index 0)
static unsigned g_psScript[RZ_ITEM_N];  // the verified answers (0 = the stock lookup answers); read by hkPsScript
static unsigned g_psHit[RZ_ITEM_N];     // pickups the stub answered this session, by item (the game thread only)
static int g_psReady;                   // the hook is in (the check passed, the write held, at least one answer)
static int g_psN;                       // answers verified
static const DWORD g_psBack = PS_BACK;

// jmp from 0x4F4790 (the caller's call pushed the return address; [esp + 4] = the item, cdecl). eax = the script.
static __declspec(naked) void hkPsScript(void)
{
    __asm {
        mov ecx, [esp + 4]
        cmp ecx, RZ_ITEM_N - 1
        ja stock
        mov eax, g_psScript[ecx * 4]
        test eax, eax
        jz stock
        inc dword ptr g_psHit[ecx * 4]
        ret
    stock:
        xor eax, eax
        jmp dword ptr [g_psBack]
    }
}

// the answered weapons as bits (item - 0x10) for weights_sim.h WtMaskNoScript (0 without the hook)
static unsigned long long PsHookBits(void) { return g_psReady ? RzHookBits(g_psScript) : 0; }

static void PsInstall(void)  // gameplay.inc GameplayInstall, before RzInit
{
    static const Site kFn = { 0x4F4790, { 0 }, 50, "7d8415fe83f663ec18ba2f9c76021123" };  // ItemGetPickupScript, whole (50 bytes)
    unsigned ans[RZ_ITEM_N];
    char ok[200], bad[200];
    RzWin w;
    GpPatch one;
    int k, o = 0, b = 0;
    memset(g_psScript, 0, sizeof g_psScript);
    g_psReady = 0, g_psN = 0;
    if (!SiteOk(&kFn)) {
        Log("pickup scripts: 004F4790 (ItemGetPickupScript, 50 bytes) is not the stock code (another mod?): no hook; Richard's "
            "Revolver, the Spade, the Rusty Axe, the Pickaxe and the Chainsaw keep no pickup script (never a drop, never at a "
            "plain spot)");
        return;
    }
    w.base = (const unsigned char *)(ULONG_PTR)RZ_DATA_LO, w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    __try {
        g_psN = RzHookAnswers(&w, ans);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_psN = 0;
        memset(ans, 0, sizeof ans);
    }
    ok[0] = bad[0] = 0;
    for (k = 0; k < RZ_HOOK_N; ++k) {
        const int it = kRzHookScripts[k].item;
        if (ans[it]) o += sprintf_s(ok + o, sizeof ok - o, "%s%s %08X", o ? ", " : "", RzItemName(it), ans[it]);
        else b += sprintf_s(bad + b, sizeof bad - b, "%s%s", b ? ", " : "", RzItemName(it));
    }
    if (!g_psN) {
        Log("pickup scripts: none of the five weapons' stock scripts checked out (%s): no hook", bad);
        return;
    }
    memcpy(g_psScript, ans, sizeof g_psScript);  // (before the jump goes live)
    GpBranch(&one, 0x4F4790, 0xE9, hkPsScript, 6);  // jmp hkPsScript; nop (mov ecx, [esp+4] and xor eax, eax: 6 bytes)
    g_psReady = GpApplyAll(&one, 1, "pickup scripts");
    if (!g_psReady) memset(g_psScript, 0, sizeof g_psScript);
    Log("pickup scripts: hook %s (004F4790 -> the stock bank-1 script for the ids the table 0062DD18 lacks: %s; every other id "
        "the stock lookup)%s%s", g_psReady ? "in" : "OFF", ok, b ? "; NOT answered (the script is not the stock one): " : "",
        b ? bad : "");
}
// the session line (randomizer.inc RzSessionLine): the pickups the hook answered, by weapon
static void PsSessionLine(void)
{
    char h[200];
    int k, o = 0;
    unsigned n = 0;
    if (!g_psReady) return;
    h[0] = 0;
    for (k = 0; k < RZ_HOOK_N; ++k) {
        const int it = kRzHookScripts[k].item;
        n += g_psHit[it];
        if (g_psHit[it]) o += sprintf_s(h + o, sizeof h - o, "%s%s %u", o ? ", " : "", RzItemName(it), g_psHit[it]);
    }
    Log("pickup scripts: session: the hook gave %u pickup(s) their script as they were set up%s%s", n, o ? ": " : "", h);
}
