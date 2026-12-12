// ================================================================ v3.65 CH365E: Unbreakable (Gameplay > Combat)
// staging/v365_rando/DESIGN.md 13.1 and CHEATS_DESIGN.md part 1; the layout's L365-6 (V365_LAYOUT.md). Included by
// sh4windowmod.c right after drops.inc. GOG v7 VAs.
//
// The wear lookup ItemGetWear 0x4F5C60 (static; item in edx, the wear in st0; 69 bytes) has ONE caller: ItemWear's
// `call 4F5C60` at 0x4F6B0A (E8 51 F1 FF FF), reached once per melee hit (PlayerWeaponWear 0x5450E0 -> HudBeltWear
// 0x516F60 -> ItemWear 0x4F6AA0) and by the Saint Medallion's wear (0x53AB76 / 0x53AB92, Refined's MedWearK). The call
// becomes `call hkUbWear` once at start-up (byte-checked: the 5 bytes and ItemGetWear's 69 by length + MD5); the stub
// reads g_ubOn on every hit: Off (or the Medallion, item 8) jumps to the stock lookup, On returns 0.0. ItemWear then
// subtracts 0.0 from the slot's condition, so its `<= 0` break test (0x4F6B0F-0x4F6B35) never holds. No byte changes at
// toggle time. Covers the belt's page 1 and the Extended Toolbelt's page 2 (inventory_cave.inc's cave at 0x4F6AE6 keeps
// edx), Henry and Playable Eileen (every melee hit goes through 0x5450E0), stacks. A club already broken stays broken (the
// broken id is another item); a worn club keeps its condition. The Medallion and Medallion Durability are unchanged.
// Fallback (documented, not built): the 13 wear floats at 0x5BF1D0 set to 0.0.
#include "unbreakable_sim.h"

#define CH365E_V65 MSG_V65  // v3.65 MERGE: W-A's enum line is in (MSG_V65 = MSG_V64 + 112); W-E owns V65 + 320..335
// v3.65 MERGE: the row's words come from the regenerated ol_words.h (L365-6's words; W-E's fallbacks deleted)

#define UB_ID0 (CH365E_V65 + 320)  // V65 + 320 label, 321 Off line, 322 On line, 323 unavailable
enum { UBM_L, UBM_D0, UBM_D1, UBM_NA, UBM_N };
typedef char UbTextsFit[UBM_N <= 4 ? 1 : -1];  // V65 + 320 .. 323 (V65 + 324 .. 335 are Discard Broken's)
static const char *const kUbName[2] = { "Off", "On" };

static volatile LONG g_ubOn;             // [Gameplay] Unbreakable (the row): read by hkUbWear on every hit
static LONG g_ubSnap;                    // its value as Options opened
static int g_ubReady;                    // the hook is in (both checks passed, the write held)
static int g_ubUnsaved;                  // the menu's value could not be written to SH4Refined.ini
static volatile LONG g_ubHits;           // hits that passed with wear 0.0 (the session line)
static LONG g_ubQBad;                    // the bad-word log line's quota
static DWORD g_ubIds[2];
static BYTE g_txtUb[UBM_N][64];
static const DWORD g_ubStock = 0x4F5C60;  // ItemGetWear

// call from 0x4F6B0A (was `call 4F5C60`): edx = the item; returns the wear in st0 like the stock function. Nothing
// but eax-free flags and st0 is touched; the stock path is a tail jump (its ret returns to 0x4F6B0F).
static __declspec(naked) void hkUbWear(void)
{
    __asm {
        cmp dword ptr [g_ubOn], 0
        je stock
        cmp edx, UB_ITEM_MEDALLION
        je stock
        inc dword ptr [g_ubHits]
        fldz
        ret
    stock:
        jmp dword ptr [g_ubStock]
    }
}

static const BYTE *UbText(int id)  // MsgText (W-A routes V65 + 320 .. 323 here)
{
    const int i = id - UB_ID0;
    return g_txtUb[i >= 0 && i < UBM_N ? i : UBM_NA];
}
static void UbTexts(void)
{
    Encode(g_txtUb[UBM_L], sizeof g_txtUb[0], OLW_COMBAT_UNBREAKABLE_L);
    Encode(g_txtUb[UBM_D0], sizeof g_txtUb[0], OLW_COMBAT_UNBREAKABLE_VD_OFF);
    Encode(g_txtUb[UBM_D1], sizeof g_txtUb[0], OLW_COMBAT_UNBREAKABLE_VD_ON);
    Encode(g_txtUb[UBM_NA], sizeof g_txtUb[0], OLW_NA_GAME);
}

// [Gameplay] Unbreakable: Off / On (0 / 1, No / Yes); missing = Off, an unknown word = Off (logged once per word)
static int UbReadKey(const char *buf)
{
    static char s_last[32] = "\x01";
    int known;
    const int v = UbOfText(buf, 0, &known);
    if (!known && strcmp(buf, s_last) && LogQuota(&g_ubQBad, 8)) Log("unbreakable: [Gameplay] Unbreakable=%s is not Off or On: Off", buf);
    strcpy_s(s_last, sizeof s_last, buf);
    return v;
}
static void UbReadIni(void)  // gameplay.inc GpReadIni (before CheatsInstall)
{
    char buf[32];
    IniStr("Gameplay", "Unbreakable", buf, sizeof buf);  // (kIniKeys' line is W-R's; "" until then = Off)
    g_ubOn = UbReadKey(buf);
    g_ubSnap = g_ubOn;
}
static void UbSetLocked(int v, const char *from)  // under GpLock
{
    const int was = g_ubOn != 0;
    if (v < 0 || v > 1) return;
    InterlockedExchange(&g_ubOn, v);
    g_ubUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "Unbreakable", kUbName[v], g_iniPath)) {
        g_ubUnsaved = 1;
        Log("unbreakable: Unbreakable %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)", kUbName[v],
            kUbName[was], from, GetLastError());
    } else {
        Log("unbreakable: Unbreakable %s (was %s; %s)%s", kUbName[v], kUbName[was], from, g_ubReady ? "" : " (its hook is not in: no effect)");
    }
}
static int __cdecl UbIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!g_ubReady) {
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: nothing to change
    }
    GpLock();
    v = StepValue(g_ubOn != 0, 2);
    if (v >= 0) UbSetLocked(v, "Options");
    GpUnlock();
    return 0;
}
static int __cdecl UbGet(void) { return g_ubReady && g_ubOn ? 1 : 0; }
static int __cdecl UbDesc(void) { return UB_ID0 + (!g_ubReady ? UBM_NA : g_ubOn ? UBM_D1 : UBM_D0); }
static void UbFillRow(DWORD *r)  // gameplay.inc GpBuildPages: the Special origin page (layout.inc copies it to Gameplay > Combat)
{
    g_ubIds[0] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 0;  // Off / On: One-Hit Kill's value texts (as Lock-On Walk's row)
    g_ubIds[1] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 1;
    FillRow(r, UbIn, UbGet, g_ubIds, 2, UB_ID0 + UBM_L, UbDesc);
}
static void UbSnapshot(void) { g_ubSnap = g_ubOn; }                              // GpSnapshot (under GpLock)
static int UbChanged(void) { return g_ubOn != g_ubSnap; }                        // GpChanged
static int UbRowChanged(void) { return g_snapOn && g_ubOn != g_ubSnap; }         // GpRowChanged (the Special origin row)
static void UbDiscard(void)                                                      // GpDiscard (under GpLock)
{
    if (g_ubOn != g_ubSnap) UbSetLocked((int)g_ubSnap, "Options: No at the exit");
}
static void UbSessionLine(void)  // the session summary (for the merge: loghealth.inc LhSessionEndC, after RzSessionLine)
{
    if (g_ubReady) LogV("unbreakable: this session %ld hit(s) passed with wear 0 (the row %s now)", g_ubHits, kUbName[g_ubOn != 0]);
}

static void UbInstall(void)  // gameplay.inc CheatsInstall (after GpReadIni)
{
    static const Site kCall = { 0x4F6B0A, { 0xE8, 0x51, 0xF1, 0xFF, 0xFF }, 5 };  // call 4F5C60 (ItemWear's only lookup)
    static const Site kWear = { 0x4F5C60, { 0 }, 69, "bf1d942e2b8c6518408df1b812d29ce0" };  // ItemGetWear, whole (69 bytes)
    GpPatch one;
    UbTexts();
    if (!SiteOk(&kCall) || !SiteOk(&kWear)) {
        Log("unbreakable: %s is not the stock code (another mod?): the option is not available",
            !SiteOk(&kCall) ? "004F6B0A (call 004F5C60)" : "004F5C60 (ItemGetWear, 69 bytes)");
        return;
    }
    GpBranch(&one, 0x4F6B0A, 0xE8, hkUbWear, 5);
    g_ubReady = GpApplyAll(&one, 1, "unbreakable");
    Log("unbreakable: hook %s (004F6B0A -> wear 0.0 for clubs and the Wine Bottle while On; the Medallion stock); the row is %s",
        g_ubReady ? "in" : "OFF", kUbName[g_ubOn != 0]);
}
