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

// ---------------------------------------------------------------- v3.69 P4: Weapon Limits' texts and the Pistol / Torch scripts
// W1.md sections 3 and 8. MSG_V66 + 116 .. 121 (P4's block): 116 Safe, 117 Off (the row's values), 118 / 119 their lines, 120 the
// pickup question and 121 the "got it" line of the two Refined scripts (bank 0: hkMsgLookup serves MSG ids of bank 0; v3.73 P2: 120 / 121 are the
// Pistol's pair, the Torch's is MSG_V66 + 133 / 134: DRAFT wording, the user's words may replace them). The scripts are the stock shape (BANK 0; ASK a;
// CALL_ON_SHOW 0x50ABE0; CASE 0 NEXT; CASE 1 STOP; SAY b; GIVE item; STOP; END), 16 static words each in the dll; the game only
// tests their pointers for non-null (EVENT_PTR) and reads them through the raw pointer.
#define PS_WL_ID0 (MSG_V66 + 116)
#define PS_WL_N 6
// v3.73 P2: the Torch's own pair (the Pistol keeps 120 / 121): MSG_V66 + 133 / 134 (X-PK's reserved 132 .. 159 run: 128 .. 132 are rzmon.inc's,
// 152 .. 159 pacediag.inc's, 133 .. 151 used by nobody; 122 .. 127 are modrows.inc's, so the P4 block has no room after 121)
#define PS_WL2_ID0 (MSG_V66 + RzWlPickK(0x34, 0))
#define PS_WL2_N 2
static BYTE g_psWlTxt[PS_WL_N + PS_WL2_N][64];
static unsigned g_psPistolScr[16], g_psTorchScr[16];
static int g_psRefined;  // the Refined Pistol / Torch answers are in g_psScript
static const BYTE *PsWlText(int id)
{
    const int i = id - PS_WL_ID0, j = id - PS_WL2_ID0;
    return g_psWlTxt[i >= 0 && i < PS_WL_N ? i : j >= 0 && j < PS_WL2_N ? PS_WL_N + j : 0];
}
// v3.102.0 REV: the Revolver's two messages (rando_sim.h RzRevLine / RzRevMsg), made once at PsInstall
static __declspec(align(4)) BYTE g_psRevTxt[RZ_REV_N][96];
static int g_psRevOk, g_psRevSaid;
static const BYTE *__cdecl PsRevMsg(int id)  // hkMsgLookup, bank 1: NULL = the stock path
{
    int line;
    if (!g_psRevOk || (id != 0x2B && id != 0x2C)) return NULL;
    line = RzRevLine(1, id, ((int(__cdecl *)(void))0x413CA0)(),  // the Options' language byte (words.inc WD_GAME_LANG)
                     (*(volatile const BYTE *)(0x13D80A0 + 0x38F / 8) & (1 << (0x38F & 7))) != 0);  // gStoryFlags (ENM_FLAG)
    if (line < 0) return NULL;
    if (!g_psRevSaid) {
        g_psRevSaid = 1;
        Log("revolver lines: Richard is alive (flag 38F clear): neutral pickup text for message 1:%02X (first use this session)", id);
    }
    return g_psRevTxt[line];
}
static void PsWlTexts(void)
{
    Encode(g_psWlTxt[0], 64, OLW_CHANCES_WEAPON_LIMITS_V_SAFE);
    Encode(g_psWlTxt[1], 64, OLW_CHANCES_WEAPON_LIMITS_V_OFF);
    Encode(g_psWlTxt[2], 64, OLW_CHANCES_WEAPON_LIMITS_VD_SAFE);
    Encode(g_psWlTxt[3], 64, OLW_CHANCES_WEAPON_LIMITS_VD_OFF);
    if (!RzMsgBytes(g_psWlTxt[4], 64, "There's a pistol here. Take it?", 1)) g_psWlTxt[4][0] = 0, g_psWlTxt[4][1] = 0x80, g_psWlTxt[4][2] = g_psWlTxt[4][3] = 0xFF;
    if (!RzMsgBytes(g_psWlTxt[5], 64, "You got the Pistol.", 0)) g_psWlTxt[5][0] = 0, g_psWlTxt[5][1] = 0x80, g_psWlTxt[5][2] = g_psWlTxt[5][3] = 0xFF;
    if (!RzMsgBytes(g_psWlTxt[6], 64, "There's a torch here. Take it?", 1)) g_psWlTxt[6][0] = 0, g_psWlTxt[6][1] = 0x80, g_psWlTxt[6][2] = g_psWlTxt[6][3] = 0xFF;
    if (!RzMsgBytes(g_psWlTxt[7], 64, "You got the Torch.", 0)) g_psWlTxt[7][0] = 0, g_psWlTxt[7][1] = 0x80, g_psWlTxt[7][2] = g_psWlTxt[7][3] = 0xFF;
    g_rzIdsLimits[0] = PS_WL_ID0 + 1, g_rzIdsLimits[1] = PS_WL_ID0;  // v3.91 ORDER: by place: Off, Safe
}
// the message hook is Refined's (the same test as discard.inc DcAvail): the two Refined scripts' texts are served
static int PsMsgHookLive(void)
{
    return *(const BYTE *)0x50C440 == 0xE9 && 0x50C440 + 5 + *(const DWORD *)0x50C441 == (DWORD)(ULONG_PTR)hkMsgLookup;
}
static void PsRefinedBuild(void)  // PsInstall, before the jump goes live (the Refined answers join g_psScript)
{
    RzRefinedScript(g_psPistolScr, MSG_V66 + RzWlPickK(0x10, 0), MSG_V66 + RzWlPickK(0x10, 1), 0x10);
    RzRefinedScript(g_psTorchScr, MSG_V66 + RzWlPickK(0x34, 0), MSG_V66 + RzWlPickK(0x34, 1), 0x34);  // v3.73 P2: its own pair
    g_psRefined = 0;
    if (!RzRefinedScriptOk(g_psPistolScr, 0x10) || !RzRefinedScriptOk(g_psTorchScr, 0x34)) return;
    if (!((unsigned)(ULONG_PTR)g_psPistolScr & 0x4FFFFFFFu) || !((unsigned)(ULONG_PTR)g_psTorchScr & 0x4FFFFFFFu)) return;  // EVENT_PTR's null test
    g_psScript[0x10] = (unsigned)(ULONG_PTR)g_psPistolScr, g_psScript[0x34] = (unsigned)(ULONG_PTR)g_psTorchScr;
    g_psRefined = 1;
}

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
static unsigned long long PsHookBits(void)
{
    unsigned long long b;
    if (!g_psReady) return 0;
    b = RzHookBits(g_psScript);
    if (!PsMsgHookLive()) b &= ~((1ull << (0x10 - 0x10)) | (1ull << (0x34 - 0x10)));  // v3.69 P4: their texts are Refined's
    return b;
}

static void PsInstall(void)  // gameplay.inc GameplayInstall, before RzInit
{
    static const Site kFn = { 0x4F4790, { 0 }, 50, "7d8415fe83f663ec18ba2f9c76021123" };  // ItemGetPickupScript, whole (50 bytes)
    unsigned ans[RZ_ITEM_N];
    char ok[200], bad[200];
    RzWin w;
    GpPatch one;
    int k, o = 0, b = 0, hers = 0;
    memset(g_psScript, 0, sizeof g_psScript);
    g_psReady = 0, g_psN = 0, g_psRefined = 0;
    PsWlTexts();  // v3.69 P4 (before every early return: the Weapon Limits row's words)
    g_psRevOk = RzRevMsg(g_psRevTxt[0], 96, 0) && RzRevMsg(g_psRevTxt[1], 96, 1);  // v3.102.0 REV (needs only the message hook)
    if (!SiteOk(&kFn)) {
        Log("pickup scripts: 004F4790 (ItemGetPickupScript, 50 bytes) is not the stock code (another mod?): no hook; Richard's "
            "Revolver, the Spade, the Rusty Axe, the Pickaxe and the Chainsaw keep no pickup script (never a drop, never at a "
            "plain spot)");
        return;
    }
    w.base = (const unsigned char *)(ULONG_PTR)RZ_DATA_LO, w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    __try {
        g_psN = RzHookAnswers(&w, ans);
        hers = RzHersAnswers(&w, ans);  // v3.105.0 EILEEN WPN: + Eileen's five (the table has none of them)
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
    PsRefinedBuild();  // v3.69 P4: + the Pistol and the Torch (their own scripts; used only by Weapon Limits Off)
    GpBranch(&one, 0x4F4790, 0xE9, hkPsScript, 6);  // jmp hkPsScript; nop (mov ecx, [esp+4] and xor eax, eax: 6 bytes)
    g_psReady = GpApplyAll(&one, 1, "pickup scripts");
    if (!g_psReady) memset(g_psScript, 0, sizeof g_psScript);
    Log("pickup scripts: hook %s (004F4790 -> the stock bank-1 script for the ids the table 0062DD18 lacks: %s; every other id "
        "the stock lookup)%s%s", g_psReady ? "in" : "OFF", ok, b ? "; NOT answered (the script is not the stock one): " : "",
        b ? bad : "");
    Log("pickup scripts: Playable Eileen's weapons: %d of 5 stock scripts checked out", g_psReady ? hers : 0);  // v3.105.0 EILEEN WPN
    Log("pickup scripts: v3.69 Refined scripts for the Pistol and the Torch (Weapon Limits Off only; texts MSG_V66 + 120 / 121): %s",
        g_psRefined && g_psReady ? "in" : "NOT in (the shape or the pointer check failed)");
}
// the session line (randomizer.inc RzSessionLine): the pickups the hook answered, by weapon
static void PsSessionLine(void)
{
    char h[400];
    int k, o = 0;
    unsigned n = 0;
    if (!g_psReady) return;
    h[0] = 0;
    for (k = 0; k < RZ_HOOK_N; ++k) {
        const int it = kRzHookScripts[k].item;
        n += g_psHit[it];
        if (g_psHit[it]) o += sprintf_s(h + o, sizeof h - o, "%s%s %u", o ? ", " : "", RzItemName(it), g_psHit[it]);
    }
    for (k = 0x80; k < 0x80 + WT_N_HERS; ++k)  // v3.105.0 EILEEN WPN
        if (g_psHit[k] && o < (int)sizeof h - 60) o += sprintf_s(h + o, sizeof h - o, "%s%s %u", o ? ", " : "", RzItemName(k), g_psHit[k]), n += g_psHit[k];
    if (g_psHit[0x10] || g_psHit[0x34])  // v3.69 P4
        o += sprintf_s(h + o, sizeof h - o, "%sPistol %u, Torch %u", o ? ", " : "", g_psHit[0x10], g_psHit[0x34]), n += g_psHit[0x10] + g_psHit[0x34];
    Log("pickup scripts: session: the hook gave %u pickup(s) their script as they were set up%s%s", n, o ? ": " : "", h);
}
