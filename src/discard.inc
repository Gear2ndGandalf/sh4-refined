// ================================================================ v3.65 CH365E: Discard Broken (Gameplay > Items)
// staging/v365_rando/DISCARD_DESIGN.md (Codex-approved; replaces DESIGN.md's Put Down Items) and the layout's L365-7
// (V365_LAYOUT.md). Included by sh4windowmod.c right after unbreakable.inc. GOG v7 VAs.
//
// The game refuses the use of a broken golf club on the belt without a word (PlayerItemUse 0x530130, use class 4:
// PlayerWeaponIsBroken 0x544D80 is always 1 for the 12 broken clubs). With [Gameplay] DiscardBroken On that use opens the
// game's own blue Yes/No box "It's broken. Discard?" with No first; Yes removes one through the game's HudBeltRemoveAt
// 0x516E30 (the heal items' path: the slot rises and fades, the belt closes the gap). No floor item, no save change (the
// pocket block is saved whole). The Broken Wine Bottle still stabs: no box for it (discard_sim.h DcIsBroken).
//
// Two call sites, byte-checked and written as one set at start-up (all or nothing), the flag read live (no byte changes
// at toggle time):
// - 0x5304BB `call 544D80` (the worlds; every gate of PlayerItemUse has run): -> hkDcBroken, which calls 0x544D80 itself
//   and returns its answer (the stock refusal is unchanged); a broken club (answer 1) records a request.
// - 0x53046B `mov eax, [FD5A90]` (gGame.stage; Room 302 refuses class 4 here, before the site above): -> hkDcR302 (naked),
//   which does the load itself, keeps every register and, in stage 1 with a broken club and the four busy words zero,
//   records a request. The stock `cmp eax, 1 / je` after it then refuses as before. Its state assumption is proven: the
//   use reaches the class switch only with [p+0x214] 0 (0x5328C0) or 0x63 (0x53019E), exactly class 4's own gate.
// The request runs in DcTick (quicksave.inc QsTick, game thread, before the tick's 0x4F8BA0): the world at rest (no sub-
// mode or request, phase 0, the belt idle, no message box) and the slot still holding the club; then the game's overlay
// (0x4F8DD0 sub-mode 1, the world stopped under the frozen picture, the HUD off) with DcAskFrame as its callback (0x4F8E40),
// which opens the box (MsgBoxOpen 0x50C2A0, bank 0, id V65 + 328: Refined's text through the 0x50C440 lookup), waits for
// the answer (state 4: 0 Yes / 1 No; cancel = No), clears it (0x50AE00) and leaves the overlay (0x4F8E60). The quit prompt
// and the game's own message scripts (MsgScriptUpdate 0x50A5A0) drive the same calls.
#include "discard_sim.h"

// v3.65 MERGE: the row's words come from the regenerated ol_words.h (L365-7's words; W-E's fallbacks deleted)
#define DC_ASK_TEXT "It's broken. Discard?"  // the user's sentence (L365-7); "Yes" / "No" are the game's own words

#define DC_ID0 (CH365E_V65 + 324)  // V65 + 324 label, 325 Off line, 326 On line, 327 unavailable, 328 the prompt, 329 .. 335 spare
enum { DCM_L, DCM_D0, DCM_D1, DCM_NA, DCM_ASK, DCM_N };
#define DC_ID_ASK (DC_ID0 + DCM_ASK)
typedef char DcTextsFit[DC_ID0 + 12 == CH365E_V65 + 336 && DCM_N <= 12 ? 1 : -1];  // W-E's ids end at V65 + 335
static const char *const kDcName[2] = { "Off", "On" };

static volatile LONG g_dcOn = 1;         // [Gameplay] DiscardBroken (the row; default On: a fix, it asks first)
static LONG g_dcSnap;                    // its value as Options opened
static int g_dcReady;                    // both hooks are in and every called game function is stock
static int g_dcRouted;                   // the prompt's id reaches DcText through MsgText (the merge's MSG_V65 block)
static int g_dcUnsaved, g_dcFaultSaid;   // the menu's value could not be written; the fault's line was logged
static volatile LONG g_dcFault;          // a fault this session: Discard is off (the row says unavailable)
static LONG g_dcQBad, g_dcQReq, g_dcQDrop;  // log quotas
static DWORD g_dcIds[2];
static BYTE g_txtDc[DCM_N][64];
// the request (written by the use hooks, read by DcTick: both on the game thread)
static int g_dcReqOn, g_dcReqSlot, g_dcReqItem, g_dcReqStage, g_dcReqRoom;
static LONG g_dcReqFlip, g_dcReqPage, g_dcAskFlip;  // v3.65 FIX1 P1C-DISCARD-001: the belt's flip count / page at the use
static DWORD g_dcReqTick;
static const char *g_dcReqWhere;
// the box (DcTick opens the overlay, DcAskFrame runs it: game thread)
static int g_dcAskOn, g_dcAskStep, g_dcAskSlot, g_dcAskItem;
static DWORD g_dcAskT0;
static LONG g_dcAsked, g_dcYes, g_dcNo, g_dcDropped;  // the session line

typedef int(__cdecl *DcFn0)(void);
typedef int(__cdecl *DcFn1)(int);
typedef int(__cdecl *DcFn2)(int, int);
#define DC_SUB (*(volatile int *)0x107BF54)       // the sub-mode state (0 none, -1 starting, 1 overlay, 2 pause, 8 leaving)
#define DC_SUBREQ (*(volatile int *)0x107BF58)    // the sub-mode request
#define DC_SUBCB (*(volatile DWORD *)0x107BF5C)   // the overlay callback
#define DC_PHASE (*(volatile int *)0xFD5C20)      // the game phase (0 gameplay)
#define DC_STAGE (*(volatile int *)0xFD5A90)      // gGame.stage (1 Room 302)
#define DC_ROOM (*(volatile int *)0xFD5A94)       // gGame.room
#define DC_BELT_STATE (*(volatile int *)0x108EC8C)  // gHudBelt.state
#define DC_BELT_REQ (*(volatile int *)0x108EC98)    // gHudBelt.request
#define DC_BELT_REQSLOT (*(volatile int *)0x108EC9C)  // gHudBelt.requestSlot (v3.65 FIX2 CH365E-DISCARD-001)
#define DC_BOX_STATE (*(volatile int *)0x108CF60)   // gMsgBox.state
#define DC_BOX_STR (*(const BYTE *volatile *)0x108CF78)  // gMsgBox.str (the page shown)
#define DC_POCKET_ID(slot) (*(volatile const BYTE *)(0x13D7B60 + 8 * (slot) + 6))  // ItemSlot { f32, u16 count, u8 id, u8 }
#define DC_POCKET_N(slot) (*(volatile const WORD *)(0x13D7B60 + 8 * (slot) + 4))

static int DcAvail(void)  // Discard can run now: hooks in, the 0x4EF982 dispatcher (DcTick), the text routed, no fault
{
    return g_dcReady && g_qsTickOn && g_dcRouted && !g_dcFault && *(const BYTE *)0x50C440 == 0xE9 &&
           0x50C440 + 5 + *(const DWORD *)0x50C441 == (DWORD)(ULONG_PTR)hkMsgLookup;  // the message lookup is Refined's
}
static void DcFaultSay(const char *where, DWORD code)
{
    InterlockedExchange(&g_dcFault, 1);
    if (!g_dcFaultSaid++)
        LogAnomaly("discard", "%s faulted (code %08lX): Discard Broken is off for this session (the row says unavailable)", where, code);
}

// ---------------------------------------------------------------- the texts and the row (Gameplay > Items)
static const BYTE *DcText(int id)  // MsgText (W-A routes V65 + 324 .. 335 here)
{
    const int i = id - DC_ID0;
    return g_txtDc[i >= 0 && i < DCM_N ? i : DCM_NA];
}
static void DcEncodeAsk(void)
{
    if (!DcAskBytes(g_txtDc[DCM_ASK], sizeof g_txtDc[0], DC_ASK_TEXT)) Log("discard: the prompt's text does not fit its buffer");
}
static void DcTexts(void)
{
    Encode(g_txtDc[DCM_L], sizeof g_txtDc[0], OLW_ITEMS_DISCARD_BROKEN_L);
    Encode(g_txtDc[DCM_D0], sizeof g_txtDc[0], OLW_ITEMS_DISCARD_BROKEN_VD_OFF);
    Encode(g_txtDc[DCM_D1], sizeof g_txtDc[0], OLW_ITEMS_DISCARD_BROKEN_VD_ON);
    Encode(g_txtDc[DCM_NA], sizeof g_txtDc[0], OLW_NA_GAME);
    DcEncodeAsk();
}
static int DcReadKey(const char *buf)  // [Gameplay] DiscardBroken: Off / On (0 / 1, No / Yes); missing or unknown = On
{
    static char s_last[32] = "\x01";
    int known;
    const int v = UbOfText(buf, 1, &known);  // (unbreakable_sim.h: the same words)
    if (!known && strcmp(buf, s_last) && LogQuota(&g_dcQBad, 8)) Log("discard: [Gameplay] DiscardBroken=%s is not Off or On: On", buf);
    strcpy_s(s_last, sizeof s_last, buf);
    return v;
}
static void DcReadIni(void)  // gameplay.inc GpReadIni (before CheatsInstall)
{
    char buf[32];
    IniStr("Gameplay", "DiscardBroken", buf, sizeof buf);  // (kIniKeys' line is W-R's; "" until then = On)
    g_dcOn = DcReadKey(buf);
    g_dcSnap = g_dcOn;
}
static void DcSetLocked(int v, const char *from)  // under GpLock
{
    const int was = g_dcOn != 0;
    if (v < 0 || v > 1) return;
    InterlockedExchange(&g_dcOn, v);
    g_dcUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "DiscardBroken", kDcName[v], g_iniPath)) {
        g_dcUnsaved = 1;
        Log("discard: DiscardBroken %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)", kDcName[v],
            kDcName[was], from, GetLastError());
    } else {
        Log("discard: DiscardBroken %s (was %s; %s)%s", kDcName[v], kDcName[was], from, DcAvail() ? "" : " (not available: no effect)");
    }
}
static int __cdecl DcIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!DcAvail()) {
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: nothing to change
    }
    GpLock();
    v = StepValue(g_dcOn != 0, 2);
    if (v >= 0) DcSetLocked(v, "Options");
    GpUnlock();
    return 0;
}
static int __cdecl DcGet(void) { return DcAvail() && g_dcOn ? 1 : 0; }
static int __cdecl DcDesc(void) { return DC_ID0 + (!DcAvail() ? DCM_NA : g_dcOn ? DCM_D1 : DCM_D0); }
static void DcFillRow(DWORD *r)  // gameplay.inc GpBuildPages: the Special origin page (layout.inc copies it to Gameplay > Items)
{
    g_dcIds[0] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 0;  // Off / On: One-Hit Kill's value texts (as Lock-On Walk's row)
    g_dcIds[1] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 1;
    FillRow(r, DcIn, DcGet, g_dcIds, 2, DC_ID0 + DCM_L, DcDesc);
}
static void DcSnapshot(void) { g_dcSnap = g_dcOn; }                              // GpSnapshot (under GpLock)
static int DcChanged(void) { return g_dcOn != g_dcSnap; }                        // GpChanged
static int DcRowChanged(void) { return g_snapOn && g_dcOn != g_dcSnap; }         // GpRowChanged (the Special origin row)
static void DcDiscardEdits(void)                                                 // GpDiscard (under GpLock)
{
    if (g_dcOn != g_dcSnap) DcSetLocked((int)g_dcSnap, "Options: No at the exit");
}
static void DcSessionLine(void)  // the session summary (for the merge: loghealth.inc LhSessionEndC, after RzSessionLine)
{
    if (g_dcReady)
        LogV("discard: this session %ld box(es) shown: %ld Yes (discarded), %ld No; %ld request(s) dropped (the row %s now)", g_dcAsked,
             g_dcYes, g_dcNo, g_dcDropped, kDcName[g_dcOn != 0]);
}

// ---------------------------------------------------------------- the use hooks (game thread, inside PlayerItemUse)
static void DcRequest(int slot, int item, const char *where)
{
    if (g_dcAskOn || g_dcReqOn) return;  // a box is up or one is pending: this use is the game's (refused) only
    g_dcReqOn = 1;
    g_dcReqSlot = slot;
    g_dcReqItem = item;
    g_dcReqTick = GetTickCount();
    g_dcReqStage = DC_STAGE;
    g_dcReqRoom = DC_ROOM;
    g_dcReqWhere = where;
    g_dcReqFlip = INV_PK_COUNT, g_dcReqPage = INV_PK_PAGE;  // v3.65 FIX1 P1C-DISCARD-001
    if (LogQuota(&g_dcQReq, 100))
        LogV("discard: %s used in slot %d of belt page %ld (%s): the box opens when the world is at rest", RzItemName(item), slot,
             g_dcReqPage + 1, where);  // v3.65 FIX1 P1C-DISCARD-001: + the page
}
static int DcCursor(void) { return ((DcFn0)0x515180)() & 0xFFFF; }  // HudBeltGetCursor (the slot PlayerItemUse used)

// call from 0x5304BB (was `call 544D80`, PlayerWeaponIsBroken; edi = the item, pushed): the stock answer, always
static int __cdecl hkDcBroken(int item)
{
    const int r = ((DcFn1)0x544D80)(item);
    if (r && g_dcOn && DcIsBroken(item)) {
        __try {
            if (DcAvail()) DcRequest(DcCursor(), item, "the worlds");
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            DcFaultSay("the use hook 005304BB", GetExceptionCode());
        }
    }
    return r;
}
// Room 302 (stage 1): hkDcR302's C half; item = edi, p = esi (gGame.playerCur)
static void __cdecl DcR302Use(int item, const BYTE *p)
{
    __try {
        if (p && DcAvail() &&
            DcR302Wants(g_dcOn != 0, DC_STAGE, item, *(const int *)(p + 0x220), *(const int *)(p + 0x218), *(const int *)(p + 0x228),
                        *(const int *)(p + 0x3B0)))
            DcRequest(DcCursor(), item, "Room 302");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DcFaultSay("the Room 302 use hook 0053046B", GetExceptionCode());
    }
}
// call from 0x53046B (was `mov eax, [FD5A90]`, 5 bytes): the stolen load, every register kept; eax = the stage after it
static __declspec(naked) void hkDcR302(void)
{
    __asm {
        mov eax, 0xFD5A90
        mov eax, [eax]
        cmp eax, 1
        jne done
        cmp dword ptr [g_dcOn], 0
        je done
        pushad
        cld
        push esi
        push edi
        call DcR302Use
        add esp, 8
        popad
    done:
        ret
    }
}

// ---------------------------------------------------------------- the box (the overlay's callback, game thread)
static void DcDiscard(int slot, int item)  // Yes: the game's own removal of one (count - 1; at 0 the gap closes)
{
    const int ok = slot >= 0 && slot < DC_BELT_SLOTS, now = ok ? DC_POCKET_ID(slot) : -1, n = ok ? DC_POCKET_N(slot) : 0;
    if (!ok || now != item || !DcIsBroken(now)) {
        Log("discard: Yes, but slot %d no longer holds the %s (it holds %02X): nothing removed", slot, RzItemName(item), now);
        return;
    }
    if (INV_PK_COUNT != g_dcAskFlip) {  // v3.65 FIX1 P1C-DISCARD-001: (flips are refused while the overlay runs: never seen)
        Log("discard: Yes, but the belt page flipped since the use: nothing removed");
        return;
    }
    {  // v3.65 FIX2 CH365E-DISCARD-001: ONE of a stack (discard_sim.h DcAfterRemove): 0x516E30's consume takes one, the
       // entry and its slot stay while more remain (no animation), the belt is rebuilt so the count drawn is the new one
        const int reqWas = DC_BELT_REQ, reqSlotWas = DC_BELT_REQSLOT;
        int idNow, nNow, anim, r;
        ((DcFn1)0x516E30)(slot);  // HudBeltRemoveAt
        idNow = DC_POCKET_ID(slot), nNow = DC_POCKET_N(slot);
        anim = DC_BELT_REQ == 2 && DC_BELT_REQSLOT == slot && !(reqWas == 2 && reqSlotWas == slot);
        r = DcAfterRemove(item, n, idNow, nNow, anim);
        if (r == DCR_ONE_LEFT) ((DcFn0)0x514C40)();  // HudBeltRebuild (0x516E30 rebuilt the belt before its count - 1)
        InterlockedIncrement(&g_dcYes);
        Log("discard: Yes: one %s (%02X) removed from slot %d of belt page %d (%d there before, %d now%s)", RzItemName(item), item, slot,
            (int)INV_PK_PAGE + 1, n, r == DCR_ONE_LEFT ? nNow : 0, r == DCR_ONE_LEFT ? ": the rest stays in the slot" : "");
        if (r == DCR_WRONG)
            LogAnomaly("discard", "slot %d after the removal holds %02X x %d (was the %s x %d; the belt %s): not one of a stack", slot,
                       idNow, nNow, RzItemName(item), n, anim ? "animated it" : "did not animate");
    }
}
static void DcAskLeave(void)
{
    g_dcAskStep = 2;
    ((DcFn0)0x4F8E60)();  // leave the overlay: sub-mode 8, next frame the HUD and the belt are back
}
static void __cdecl DcAskFrame(void)
{
    __try {
        if (g_dcAskStep == 0) {
            if (DC_BOX_STATE != 0) {  // someone opened a box since DcTick: no prompt (nothing lost)
                Log("discard: the message box is in use (state %d): no prompt", DC_BOX_STATE);
                InterlockedIncrement(&g_dcDropped);
                DcAskLeave();
                return;
            }
            ((DcFn2)0x50C2A0)(0, DC_ID_ASK);  // MsgBoxOpen: the Yes/No page (0xFFF6: No first)
            g_dcAskStep = 1;
            g_dcAskT0 = GetTickCount();
            InterlockedIncrement(&g_dcAsked);
            LogV("discard: the box for the %s in slot %d (state %d, answer %d)", RzItemName(g_dcAskItem), g_dcAskSlot, DC_BOX_STATE,
                 ((DcFn0)0x50C210)());
            return;
        }
        if (g_dcAskStep == 1) {
            const int st = ((DcFn0)0x50ADF0)(), a = ((DcFn0)0x50C210)();
            const int r = DcBoxStep(st, a, GetTickCount() - g_dcAskT0);
            if (r == DCB_WAIT) return;
            ((DcFn0)0x50AE00)();  // MsgBoxClear
            if (r == DCB_YES) {
                DcDiscard(g_dcAskSlot, g_dcAskItem);
            } else {
                InterlockedIncrement(&g_dcNo);
                if (r == DCB_NO) LogV("discard: No: the %s stays", RzItemName(g_dcAskItem));
                else LogAnomaly("discard", "the box %s (state %d): taken as No, the %s stays", r == DCB_LOST ? "was closed by another path" :
                                "never showed its answers within 2 s", st, RzItemName(g_dcAskItem));
            }
            DcAskLeave();
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DcFaultSay("the box's overlay callback", GetExceptionCode());
        __try {
            if (g_dcAskStep != 2) {
                g_dcAskStep = 2;
                ((DcFn0)0x4F8E60)();
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
}
// the overlay callback for 0x4F8E40 (called with `call eax` at 0x4F92CF): every register kept, as extramenu.inc's
static __declspec(naked) void hkDcAskCb(void)
{
    __asm {
        pushad
        cld
        call DcAskFrame
        popad
        ret
    }
}
// post.inc PpSceneGate and screenfx.inc's overlay test: the box keeps the scene filter as the game's message overlay does
static DWORD DcAskFrameAddr(void) { return (DWORD)(ULONG_PTR)hkDcAskCb; }

// ---------------------------------------------------------------- the tick (quicksave.inc QsTick, game thread)
static void DcTick(void)
{
    __try {
        if (g_dcAskOn && g_dcAskStep != 2 && DC_SUB == 0 && DC_SUBREQ == 0) {  // the overlay ended without our callback
            if (DC_BOX_STATE != 0 && DC_BOX_STR >= g_txtDc[DCM_ASK] && DC_BOX_STR < g_txtDc[DCM_ASK] + sizeof g_txtDc[0])
                ((DcFn0)0x50AE00)();  // our box would stay up in play: cleared
            LogAnomaly("discard", "the box's overlay ended by another path (step %d): nothing removed", g_dcAskStep);
            g_dcAskStep = 2;
        }
        if (g_dcAskOn && g_dcAskStep == 2 && DC_SUBCB != DcAskFrameAddr()) g_dcAskOn = 0;  // ours has left
        if (!g_dcReqOn || g_dcAskOn) return;
        {
            DcReqState s;
            int why, step;
            s.on = g_dcOn != 0;
            s.avail = DcAvail();
            s.slot = g_dcReqSlot;
            s.item = g_dcReqItem;
            s.slotItem = s.slot >= 0 && s.slot < DC_BELT_SLOTS ? DC_POCKET_ID(s.slot) : -1;
            s.moved = DC_STAGE != g_dcReqStage || DC_ROOM != g_dcReqRoom;
            s.flipped = INV_PK_COUNT != g_dcReqFlip;  // v3.65 FIX1 P1C-DISCARD-001
            s.subMode = DC_SUB, s.subReq = DC_SUBREQ, s.phase = DC_PHASE;
            s.beltState = DC_BELT_STATE, s.beltReq = DC_BELT_REQ, s.boxState = DC_BOX_STATE;
            s.ageMs = GetTickCount() - g_dcReqTick;
            step = DcStep(&s, &why);
            if (step == 0) return;
            g_dcReqOn = 0;
            if (step < 0) {
                static const char *const kWhy[DCW_N] = { "ok", "the row is off or not available", "not a belt slot",
                                                         "the slot no longer holds it", "not a broken club",
                                                         "another room or stage", "the belt page flipped",
                                                         "a menu or overlay stayed up", "not gameplay", "the belt kept moving",
                                                         "the message box stayed in use" };
                InterlockedIncrement(&g_dcDropped);
                if (LogQuota(&g_dcQDrop, 100))
                    LogV("discard: the request for the %s (%s) dropped after %u ms: %s", RzItemName(s.item), g_dcReqWhere, s.ageMs,
                         why >= 0 && why < DCW_N ? kWhy[why] : "?");
                return;
            }
            if (!((DcFn0)0x4F8DD0)()) {  // sub-modes are off (an event) or one started this tick: nothing lost
                InterlockedIncrement(&g_dcDropped);
                if (LogQuota(&g_dcQDrop, 100)) LogV("discard: no overlay now (sub-mode %d): the %s's request dropped", DC_SUB, RzItemName(s.item));
                return;
            }
            g_dcAskSlot = s.slot;
            g_dcAskItem = s.item;
            g_dcAskFlip = g_dcReqFlip;  // v3.65 FIX1 P1C-DISCARD-001
            g_dcAskStep = 0;
            g_dcAskOn = 1;
            if (!((DcFn1)0x4F8E40)((int)DcAskFrameAddr())) {  // never seen: the overlay without its callback would never end
                g_dcAskStep = 2;
                ((DcFn0)0x4F8E60)();
                LogAnomaly("discard", "the overlay took no callback: left at once");
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_dcReqOn = 0;
        DcFaultSay("the tick", GetExceptionCode());
    }
}

// ---------------------------------------------------------------- install (gameplay.inc CheatsInstall, after GpReadIni)
static void DcInstall(void)
{
    static const Site kUse = { 0x5304BA, { 0x57, 0xE8, 0xC0, 0x48, 0x01, 0x00, 0x83, 0xC4, 0x04, 0x85, 0xC0, 0x0F, 0x85, 0x85, 0x00,
                                           0x00 }, 16 };  // push edi; call 544D80; add esp, 4; test eax, eax; jne 530550
    static const Site kR302 = { 0x53046B, { 0xA1, 0x90, 0x5A, 0xFD, 0x00, 0x83, 0xF8, 0x01, 0x0F, 0x84, 0xD7, 0x00, 0x00, 0x00 },
                                14 };  // mov eax, [FD5A90]; cmp eax, 1; je 530550
    static const Site kFns[] = {
        { 0x544D80, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x57, 0x56, 0x33, 0xFF }, 9 },  // PlayerWeaponIsBroken
        { 0x4F8DD0, { 0xA1, 0x50, 0xBF, 0x07, 0x01, 0x85, 0xC0 }, 7 },              // overlay request (sub-mode 1)
        { 0x4F8E40, { 0xA1, 0x54, 0xBF, 0x07, 0x01, 0x85, 0xC0 }, 7 },              // overlay callback
        { 0x4F8E60, { 0xE8, 0x8B, 0xA3, 0xF0, 0xFF }, 5 },                          // leave the overlay
        { 0x50C2A0, { 0x8B, 0x44, 0x24, 0x08, 0x8B, 0x4C, 0x24, 0x04, 0x50, 0x51 }, 10 },  // MsgBoxOpen
        { 0x50ADF0, { 0xA1, 0x60, 0xCF, 0x08, 0x01, 0xC3 }, 6 },                    // MsgBoxGetState
        { 0x50C210, { 0xA1, 0x90, 0xCF, 0x08, 0x01, 0xC3 }, 6 },                    // MsgBoxGetAnswer
        { 0x50AE00, { 0x33, 0xC0, 0xA3, 0x60, 0xCF, 0x08, 0x01 }, 7 },              // MsgBoxClear
        { 0x516E30, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x57, 0x56 }, 7 },              // HudBeltRemoveAt
        { 0x515180, { 0x66, 0xA1, 0x84, 0xEC, 0x08, 0x01, 0xC3 }, 7 },              // HudBeltGetCursor
        { 0x514C40, { 0x83, 0xEC, 0x0C, 0x53, 0x56, 0x57, 0x33, 0xFF }, 8 },        // HudBeltRebuild (v3.65 FIX2 CH365E-DISCARD-001)
    };
    GpPatch set[2];
    int i;
    DcTexts();
    g_dcRouted = DC_ID_ASK < MSG_END && MsgText(DC_ID_ASK) == g_txtDc[DCM_ASK];
    if (!g_dcRouted)
        Log("discard: the prompt's text id %d does not reach discard.inc's DcText through MsgText (MSG_END %d): Discard Broken is "
            "not installed (the row says unavailable)", DC_ID_ASK, MSG_END);
    if (!SiteOk(&kUse) || !SiteOk(&kR302)) {
        Log("discard: %s is not the stock code (another mod?): Discard Broken is not available",
            !SiteOk(&kUse) ? "005304BA (call 00544D80)" : "0053046B (the Room 302 test)");
        return;
    }
    for (i = 0; i < (int)(sizeof kFns / sizeof kFns[0]); ++i)
        if (!SiteOk(&kFns[i]) && !PeHookedCallee(kFns[i].va, "discard")) {  // Playable Eileen's hook keeps the contract
            Log("discard: %08lX is not the stock function (another mod?): Discard Broken is not available", kFns[i].va);
            return;
        }
    GpBranch(&set[0], 0x5304BB, 0xE8, hkDcBroken, 5);
    GpBranch(&set[1], 0x53046B, 0xE8, hkDcR302, 5);
    g_dcReady = GpApplyAll(set, 2, "discard");
    Log("discard: hooks %s (005304BB the worlds, 0053046B Room 302: a broken club's use opens \"%s\", No first); the row is %s",
        g_dcReady ? "in" : "OFF", DC_ASK_TEXT, kDcName[g_dcOn != 0]);
}
