// menu.inc: v3.87 M1, the floating menu's host: the way in and out, the input while it is up, the drawing. Everything runs on the game thread.
// Pure half: menu_sim.h (test\menu_test.c). Contract: menu_fwd.h. The rows are menurows.inc's, their functions menucheat.inc's, the living
// picture menulive.inc's; without it the menu stands over the game's own frozen photo and is complete.
//
// It is one of the game's own overlays (sub-mode 1), like Discard Broken's box: 0x4F8DD0 asks for it, 0x4F8E40 gives it our callback, 0x4F9110 calls
// that once a tick, 0x4F8E60 leaves it. The world and its sound stand, the HUD is off, doors and saves cannot begin. No exe byte is changed here.
//   MfPoll  omni.inc OmniSticks (0x5543C0, each input poll): the key, Back held; while open every control, then the game's pad words are blanked;
//           after closing until the closing press was let go, so that the closing click does not swing a weapon
//   MfTick  quicksave.inc QsTick, last before the stock 0x4F8BA0: the state machine (menu_sim.h MfStTick), McTick, McQueueTick
//   MhFrame the overlay's callback: one step of the controller; the menu is closed only in here, as the game's own overlays are
//   MfDraw  screenfx.inc FxAfterPost, over the finished frame: asks for the look every frame (also closed: hudstyle.inc bakes from the title on)
// Fails closed: a stock byte that differs, a missing hook, a fault or a window that cannot be drawn = no menu for the session, one log line.
#define MH_SUB (*(volatile int *)0x107BF54)    // -1 asked for, 1 overlay, 2 pause, 8 leaving
#define MH_REQ (*(volatile int *)0x107BF58)
#define MH_CB (*(volatile DWORD *)0x107BF5C)
#define MH_PHASE (*(volatile int *)0xFD5C20)
#define MH_PHOTO (*(volatile int *)0x12E3E2C)  // 0 none, 1 taken this frame, 2 shown, 3 ends
#define MH_PAD ((volatile DWORD *)0x1236C30)   // held, let go, repeat, directions held, directions pressed; then the sticks' eight floats
#define MH_ACT(n) (((const volatile DWORD *)0x107A1A0)[n])  // gInputActionMask
#define MH_MOUSE ((volatile int *)0x5FF268)    // mode, flags, dx, dy, wheel, x, y, fx, fy, buttons[3]; the poll before: + 0x30
// v3.91.2 MTEXT: the game's text (msgbox, message script, the two sound streams of 0x50 bytes)
#define MH_BOX (*(volatile int *)0x108CF60)    // 0 none, 1 / 5 / 6 a page, 3 with answers, 7 / 8 a spoken line
#define MH_BOX_FLAGS (*(volatile int *)0x108CF70)  // 2 = 0x50BE60 draws the box but takes no key and no time (0x50BE50, from the leave 0x4F9110, ends it)
#define MH_SCR(o) (*(volatile int *)(0x108CE70 + (o)))
#define MH_TEXT_CB 0x50A5A0u
#define MH_STREAM(i) ((volatile int *)(0x13CD790 + 0x50 * (i)))  // state (1 / 2 plays, 3 paused), the state before
#define MH_NODRAW_MS 2500u
#define MH_MUTE_MS 10000u
typedef int(__cdecl *MhFn0)(void);
typedef int(__cdecl *MhFn1)(int);

static int g_mhOn, g_mhOff;                    // installed; off for the session after a fault
// v3.115.0 X2: [Menu] Enabled=0. The window can still show Playable Eileen's settings (her v1.58.0 has no page of her own): one page, opened by the pause
// menu's row alone. While her table is not there (or not good) nothing of this file runs, as with the menu off (MhAway); a table that comes late needs
// nothing more: the game's code is compared once, at the start, and never written.
static int g_mhHers;
static const char *g_mhHersNo;                 // why the window cannot be used then
static MfStick g_mhStick;                      // v3.102.0 STICK: the right stick (menu_sim.h)
static int g_mhPlaceDirty;                     // v3.102.0 STICK: the stick moved the window, the file does not have the place yet
static void MhPlaceFlush(void);
static LARGE_INTEGER g_mhMoveT, g_mhMoveF;     // v3.102.0 STICK: the last step's clock (GetTickCount is too coarse for smooth motion)
static int g_mhVk, g_mhPadHold, g_mhSize;      // g_mhSize 0 = by the picture's height (menu_sim.h MfSizeNow)
static MfSt g_mhSt;
static MfUi g_mhUi;
static MfAnim g_mhAn;
static const MfRow *g_mhRow[MF_MAXROWS];
static unsigned char g_mhKind[MF_MAXROWS];
static MfPage g_mhPage = { g_mhRow, g_mhKind, 0, 0 };
static MfKeys g_mhKeys;
static MfInput g_mhIn;                         // what the polls since the last step saw
static MfHold g_mhHold;
static MfMute g_mhMute;
static unsigned g_mhMuteBy, g_mhMuteT0;        // the controls that were down at the closing and are still
static int g_mhBackEat, g_mhVkWas, g_mhWheel, g_mhIsPad, g_mhMouseOn, g_mhFrontWas, g_mhCloseSoon, g_mhLive;
static unsigned g_mhMouseT, g_mhDrawT, g_mhStepT, g_mhOpenT, g_mhSoundT, g_mhSayT;
static char g_mhSay[256];                      // MfSay's words, and in the game's own letters
static BYTE g_mhSayEnc[256];
static HstVtx g_mhVtx[MF_VTX];
static HplState g_mhHpl;                        // the HUD page's sample (MhSample)
static unsigned g_mhHplT;
static int g_mhPicStyle = HSS_GLASS;            // v3.90 HUD: the HUD's style on screen (its picture sheet's): the samples wear it, the window is Flat

static DWORD g_mhText;                         // v3.91.2 MTEXT: the text's own callback while ours stands in its place
static int g_mhFroze, g_mhStreams;             // the box is held by us; the streams that wait with a timed line (bits)

static int MfOpen(void) { return MfStOpen(&g_mhSt); }
// v3.88 M: a step works at once but is written MF_SAVE_MS later (or on release). An ini poll in between found the file of the step before and put
// that value back, and the save then kept it (points 2, 3 and 10). MfOpen: after a fault of the menu the polls must not wait for ever.
static int MfEditPending(void) { return MfOpen() && (g_mhUi.edit.dirty || g_mhUi.grab == MFH_TRACK || g_mhUi.grab == MFH_DIAL); }
static int MfFocusPage(void) { return MfOpen() ? g_mhUi.page : -1; }
static void MfCloseSoon(void) { g_mhCloseSoon = 1; }
static int MfKeyVk(void) { return g_mhOn ? g_mhVk : 0; }
static int MfHersOnly(void) { return g_mhHers; }
static int MhAway(void) { return g_mhHers && !PrwOn() && g_mhSt.st == MFS_CLOSED && !g_mhMute.on; }  // v3.115.0 X2
static int MfPauseRow(void) { return g_mhHers ? PrwOn() : g_mhOn; }  // v3.115.0 X2
static int MhCanDraw(void) { return g_hstEnable && !g_hstOff; }  // v3.87 MERGE2A: hudstyle.inc draws nothing at all with [HUD] StyleModule=0 or after a fault of its own
static int MfPauseReady(void) { return g_mhOn && !g_mhOff && MhCanDraw(); }
static int g_mhDrawn;                          // v3.97.0 ROWS: MfDraw has been called: the frame hook is in
static const char *MfRowsReach(void)           // v3.97.0 ROWS: perows.inc: NULL = the player can open this menu, else why not
{
    if (g_mhHersNo) return g_mhHersNo;          // v3.115.0 X2
    if (!MfPauseReady()) return g_mhHers && g_mhOn ? "its window cannot be drawn ([HUD] StyleModule=0, or a fault)" : "the floating menu is off";
    if (!g_mhDrawn) return "the floating menu was not drawn yet";
    if (g_mhHers) return g_extraTick ? NULL : "the pause menu has no Extra Menu";  // v3.115.0 X2
    return g_mhVk || g_mhPadHold || g_extraTick ? NULL : "nothing opens the floating menu";  // (g_extraTick: the pause's Extra Menu is in, with our row)
}
static int g_mhOwn;                            // v3.115.0 X2: the window's own answer to the pause's row
static void MfSay(const char *text)
{
    if (!text || !text[0] || !g_mhOn) return;
    if (g_mhHers && !g_mhOwn && g_mhSt.st != MFS_OPEN) return;  // v3.115.0 X2: with the menu off nobody's notice stands in play, as before
    strncpy_s(g_mhSay, sizeof g_mhSay, WdHstWord(text), _TRUNCATE);  // v3.95.0 LOAD  // v4.2.0 CYR: WdHstWord: HstText draws this one ...
    Encode(g_mhSayEnc, sizeof g_mhSayEnc, WdWord(text));             // ... and the game's letters this one
    g_mhSayT = GetTickCount() + 2000;
    if (!g_mhSayT) g_mhSayT = 1;
}
static void MhSound(int id, unsigned now, int often)  // 9C40 cursor, 9C48 select, 9C44 buzzer, 9C42 cancel
{
    if (often && now - g_mhSoundT < 60) return;  // (a held direction: not one a step)
    g_mhSoundT = now;
    ((MhFn1)0x56CC40)(id);
}

// ================================================================ in and out
static void __cdecl MhFrame(void);
static __declspec(naked) void hkMhCb(void)     // called with `call eax` at 0x4F92CF: every register kept, as hkDcAskCb
{
    __asm {
        pushad
        cld
        call MhFrame
        popad
        ret
    }
}
static DWORD MfCbAddr(void) { return (DWORD)(ULONG_PTR)hkMhCb; }
static int MhOwn(void) { return (MH_SUB == 1 || MH_REQ == 1) && MH_CB == MfCbAddr(); }
static void MhMuteStart(unsigned now) { g_mhMute.on = 1, g_mhMute.clean = 0, g_mhMuteBy = ~0u, g_mhMuteT0 = now; }
// ---- v3.91.2 MTEXT: the menu over the game's text. A spoken line in play needs nothing: its event runs in play only (task group 2) and the overlay's
// sound mode 2 holds its stream. A text with an overlay of its own (examine, item, memo, question: 0x50A5A0; Discard Broken's box) stands in phase 2
// already: only the callback is ours for a while, so its script counts nothing, reads no key and leaves nothing.
static int MhTextNow(void)
{
    const DWORD cb = MH_CB;
    if (MH_SUB != 1 || MH_PHASE != 2) return 0;
    if (cb == DcAskFrameAddr()) return MH_BOX == 3 && MH_PHOTO == 2 ? 1 : -1;
    if (cb != MH_TEXT_CB) return 0;
    return MH_PHOTO != 2 ? -1 : MfTextStands(MH_SCR(0), MH_SCR(0x44) & 0xFF, MH_SCR(0x20), MH_SCR(0x24) | MH_SCR(0x28), MH_BOX);
}
static void MhTextHold(void)                   // the tick that opens the menu
{
    int i;
    g_mhText = MH_CB, g_mhStreams = 0;
    MH_CB = MfCbAddr();
    if (g_mhText != MH_TEXT_CB || !MfTextTimed(MH_SCR(0x44) & 0xFF) || *(volatile BYTE *)0x5698B0 != 0xE9) return;
    for (i = 0; i < 2; ++i) {                  // the recording began after the overlay's own sound mode: held here, as 0x56E960 does it
        volatile int *const s = MH_STREAM(i);
        if (s[0] != 1 && s[0] != 2) continue;
        ((int(__cdecl *)(int, int))0x5698B0)(i, 1);
        s[1] = s[0], s[0] = 3, g_mhStreams |= 1 << i;
    }
}
static void MhFreeze(void)                     // each step of the open menu: a page or a question waits (a spoken line has no key and no clock here)
{
    if (MH_BOX == 0 || MH_BOX == 8) return;
    MH_BOX_FLAGS |= 2, g_mhFroze = 1;
}
static void MhBlankPad(void);
static void MhBlankMouse(void)
{
    MH_MOUSE[4] = 0, MH_MOUSE[9] = MH_MOUSE[10] = MH_MOUSE[11] = 0;
    MH_MOUSE[12 + 4] = 0, MH_MOUSE[12 + 9] = MH_MOUSE[12 + 10] = MH_MOUSE[12 + 11] = 0;
}
static int MhTextBack(void)                    // the menu has gone (or faulted): the text as it was. 1 = its overlay goes on: no leave call
{
    int i, own = 0;
    if (g_mhFroze) {
        g_mhFroze = 0, MH_BOX_FLAGS &= ~2;
        MhBlankPad(), MhBlankMouse();          // (the closing press is not the text's; the mute does the ticks after this one)
    }
    if (!g_mhText) return 0;
    for (i = 0; i < 2; ++i) {
        volatile int *const s = MH_STREAM(i);
        if (!(g_mhStreams >> i & 1) || s[0] != 3) continue;
        ((int(__cdecl *)(int, int))0x5698B0)(i, 0);
        s[0] = s[1], s[1] = 3;
    }
    g_mhStreams = 0;
    if (MhOwn() && MH_SUB == 1) {
        MhBlankPad(), MhBlankMouse();
        MfLiveDrop();                          // the photo behind the text again
        MH_CB = g_mhText, own = 1;
    }
    g_mhText = 0;
    return own;
}
static void MhGate(MfGate *g)
{
    const int act = *(volatile int *)0x10A1134;
    g->ready = g_mhOn && !g_mhOff && MhCanDraw() && DEV != NULL;
    g->front = InFront();
    g->mode = *(volatile int *)0x1236D4C, g->step = *(volatile int *)0x1236D50, g->state = *(volatile int *)0x1236D54;
    g->phase = MH_PHASE, g->picture = MH_PHOTO, g->sub = MH_SUB, g->subReq = MH_REQ;
    g->loading = *(volatile int *)0xFD5A74 || g_qsLoading;
    g->movie = *(volatile int *)0xECB1B4 != 0;
    g->roomChange = *(volatile int *)0xFD5AA0 || *(volatile int *)0xFD5AA4;
    g->dying = *(volatile int *)0xFD5BB0 || *(volatile int *)0xFD5BB4 || *(volatile int *)0xFD5BB8 || !(*(volatile float *)0x10A0F28 > 0.0f) || act == 0x64 || act == 0x65 ||
               *(volatile int *)0x10A1C34 == 0x0A;
    g->allowed = *(volatile int *)0x107BF50 && !*(volatile int *)0xFD5C28 && !*(volatile int *)0x10A1914;
    g->text = MhTextNow();                     // v3.91.2 MTEXT: (a box in play is no reason any more: MhFreeze)
    if (g_qsReq && g->text) g->text = -1;
    g->fading = g_qsReq || (g->mode == 6 && !g->text && !g_mhText && QsGuardPassing() != NULL);
}
static void MhOff(const char *where, DWORD code)  // a fault: the game gets its play back, the menu stays away until the next start
{
    const int was = MfOpen();
    g_mhOff = 1;
#ifdef EDE_HOOKS
    EdeEnd("a fault of the menu");             // v3.111.0 EDITOR E3: before the world may move
#endif
    if (code) LogAnomaly("floating menu", "%s faulted (code %08lX): the menu is off until the game is started again", where, code);
    else LogAnomaly("floating menu", "%s: the menu is off until the game is started again", where);
    __try {
        if (!MhTextBack() && was && MhOwn() && MH_SUB != 8) ((MhFn0)0x4F8E60)();  // (also when the fault came between our leaving and the call)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    __try {
        MfLiveLeave();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_mhSt.st = MFS_CLOSED, g_mhCloseSoon = 0, g_mhUi.grab = g_mhUi.hide = 0;
    if (was) MhMuteStart(GetTickCount());
}
static void MhLoad(int fresh)  // the page's rows as menurows.inc built them
{
    int i, n = MfRowCount(g_mhUi.page), d = 0;
    if (n > MF_MAXROWS) {
        static int s_said;
        if (!s_said++) LogAnomaly("floating menu", "page %d has %d rows, %d fit", g_mhUi.page, n, MF_MAXROWS);
        n = MF_MAXROWS;
    }
    for (i = 0; i < n; ++i) {
        g_mhRow[i] = MfRowAt(g_mhUi.page, i);
        if (!g_mhRow[i]) break;
        g_mhKind[i] = g_mhRow[i]->kind;
        if (g_mhKind[i] == MF_DIAL) { if (d == i && d < 3) ++d; else g_mhKind[i] = MF_BAR; }  // (a fourth dial is a bar)
    }
    g_mhPage.n = i, g_mhPage.nDial = d;
    if (fresh) MfAnimReset(&g_mhAn);
}
static int MhGeo(MfGeo *g)
{
    const int W = (int)FxW(), H = (int)FxH();
    if (W < 320 || H < 240 || W > 16384 || H > 16384) return 0;
    MfLayoutPage(W, H, MfSizeNow(g_mhSize, H), g_mhUi.px, g_mhUi.py, g_mhPage.nDial, g_mhUi.page == MFP_HUD, g);
    return 1;
}
static void MhBegin(unsigned now)  // the game took the overlay: the page as it is now
{
    MfGeo g;
    memset(&g_mhIn, 0, sizeof g_mhIn);
    g_mhWheel = 0, g_mhCloseSoon = 0, g_mhLive = 0, g_mhFrontWas = 1, g_mhMute.on = 0;
    g_mhOpenT = g_mhDrawT = g_mhStepT = now, g_mhMouseT = now - 5000;
    QueryPerformanceFrequency(&g_mhMoveF), QueryPerformanceCounter(&g_mhMoveT);  // v3.102.0 STICK
    MfUiDrop(&g_mhUi, now);
    MfRowsFresh();  // v3.97.0 ROWS
    if (!g_mhHers) MrPresetRead();  // v3.107.0 MENU: the own presets' files, once an opening
    {
        const unsigned who = g_mhUi.page == MFP_ENEMIES && g_mhUi.focus >= 0 && g_mhUi.focus < g_mhPage.n ? PaPIdOf(g_mhRow[g_mhUi.focus]) : 0;  // v3.102.0 PLAYAS: a chosen row of Play As
        MfPageBuild(g_mhUi.page);
        if (who) g_mhUi.focus = MrPaRow(who);  // v3.102.0 PLAYAS: follows its being
    }
    MhLoad(1);
    if (MhGeo(&g)) MfUiFit(&g_mhUi, &g_mhPage, &g);
}
static void MhAsk(int from)
{
    const char *const s = g_hstEnable ? MfWhyText(MFW_OFF) : "The menu is off: StyleModule is 0 in SH4Refined.ini";  // v3.87 CR2: a restart does not help there
    if (g_mhOff || !MhCanDraw()) { MfSay(s); return; }
    MfStAsk(&g_mhSt, from, GetTickCount());
}
// The pause menu's row (extramenu.inc). 1 = the pause turned into our overlay in this tick (its picture stays, no flash); 0 = the pause closes as
// Resume does and MfTick opens the menu right after it.
static int MfFromPause(void)
{
    if (EmBridgeOpen() && EmOverlay(MfCbAddr())) {
        const unsigned now = GetTickCount();
        MfKeysDead(&g_mhKeys);
        MfStTaken(&g_mhSt, 1, now);
        g_mhSt.from = MFQ_PAUSE;
        MhBegin(now);
        return 1;
    }
    MhAsk(MFQ_PAUSE);
    return 0;
}
static void MhTick(unsigned now)
{
    static const char *const kFrom[4] = { "?", "the key", "Back held", "the pause menu" };
    static unsigned s_last;
    const unsigned gap = now - s_last;
    MfGate g;
    int say, c;
    s_last = now;
    if (g_mhSt.st == MFS_CLOSED) return;
    if (gap > 250) g_mhSt.t0 += gap, g_mhDrawT = now;  // no ticks for a while (a device reset, the window dragged): that time does not count
    MhGate(&g);
    c = MfStTick(&g_mhSt, MfWhyNot(&g), MhOwn(), g.movie || g.loading || g.roomChange || g.dying || g.phase == 1, now, &say);
#ifdef EDE_HOOKS
    if (c == MFC_LEFT || c == MFC_FORGET || c == MFC_CANCEL) EdeEnd("the overlay ended");  // v3.111.0 EDITOR E3
#endif
    if (c == MFC_LEFT || c == MFC_FORGET || c == MFC_CANCEL) MhTextBack();  // v3.91.2 MTEXT: a tick after the closing press, before the game's step
    switch (c) {
    case MFC_OPEN:
        if (g.text > 0) {                      // v3.91.2 MTEXT
            MhTextHold();
            MfStTaken(&g_mhSt, 1, now);
            MhBegin(now);
            LogV("floating menu: opens over the game's text (%s; page %02X, box %d)", kFrom[g_mhSt.from & 3], MH_SCR(0x44) & 0xFF, MH_BOX);
            break;
        }
        if (!((MhFn0)0x4F8DD0)()) return;     // not this tick: asked again until MF_WAIT_MS is over
        if (!((MhFn1)0x4F8E40)((int)MfCbAddr())) {  // never seen: an overlay without its callback would never end
            ((MhFn0)0x4F8E60)();
            g_mhSt.st = MFS_CLOSED;
            LogAnomaly("floating menu", "the overlay took no callback: left at once");
            return;
        }
        MfStTaken(&g_mhSt, 1, now);
        MhBegin(now);
        LogV("floating menu: opens (%s)", kFrom[g_mhSt.from & 3]);
        break;
    case MFC_REFUSE:
        g_mhOwn = 1, MfSay(MfWhyText(say)), g_mhOwn = 0;  // v3.115.0 X2
        LogT("floating menu: not opened (%s): reason %d", kFrom[g_mhSt.from & 3], say);
        if (say == MFW_EVENT || say == MFW_MENU)  // v3.91.2 MTEXT: which word it was
            LogT("floating menu: overlays allowed %d, event %d, player held %d, sub-mode %d (%08lX), text box %d, script %d / %02X", *(volatile int *)0x107BF50,
                 *(volatile int *)0xFD5C28, *(volatile int *)0x10A1914, MH_SUB, MH_CB, MH_BOX, MH_SCR(0), MH_SCR(0x44) & 0xFF);
        break;
    case MFC_CANCEL:                           // asked for, never begun, and something else has: the overlay's words back, the scene's phase untouched
        if (MhOwn()) {
            ((MhFn0)0x4F8B80)();
            if (MH_PHOTO != 0) ((MhFn1)0x55A160)(0);  // (a photo that is being taken would stand over the scene)
            ((MhFn1)0x56E960)(-1);
            if (g.phase == 0 && !g.roomChange) ((MhFn0)0x4F5070)();
        }
        MfLiveLeave();
        Log("floating menu: something else began before it could open: taken back");
        break;
    case MFC_FORGET:
        MfLiveLeave();
        MfUiDrop(&g_mhUi, now);
        MhPlaceFlush();                        // v3.102.0 STICK
        MhMuteStart(now);
        LogAnomaly("floating menu", "its overlay ended by another path (sub-mode %d)", MH_SUB);
        break;
    default:                                   // (MFC_LEFT: the tick after the leave call; MfOpen ends here)
        if (g_mhSt.st == MFS_OPEN && !MhCanDraw()) MhOff("the drawing module went off", 0);  // (not 2.5 s of a standing game without a window)
        else if (g_mhSt.st == MFS_OPEN && g_mhSt.started && now - g_mhDrawT >= MH_NODRAW_MS) {
            if (!g.front || g_mhUi.hide || FAILED(((HRESULT(__stdcall *)(void *))VT(DEV, 3))(DEV))) g_mhDrawT = now;  // (3 = TestCooperativeLevel)
            else MhOff("the window could not be drawn for 2.5 s", 0);
        }
        break;
    }
}
static void MfTick(void)
{
    PrwTick();                                 // v3.97.0 ROWS: before all else: Playable Eileen reads it later in this tick (own guard)
    __try {
        MfRowsTick();                          // v3.88 M: before all else: also after a fault of the menu (menurows.inc)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("floating menu", "a setting that waited for the closing faulted (code %08lX): it is saved and holds from the next start", GetExceptionCode());
    }
    if (!g_mhOn) return;                       // [Menu] Enabled=0 without the window for Playable Eileen's settings: nothing at all
    __try {
        MhTick(GetTickCount());
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        MhOff("its tick", GetExceptionCode());
    }
    if (g_mhHers) return;                      // v3.115.0 X2: no cheat, no journey, no trial of the editor
    McTick();                                  // every tick, also while the menu is open and after a fault of ours (menucheat.inc; own __try)
    McaTick();                                 // v3.91 CHA: the same for menucheat_a.inc (own __try)
    // v3.88 MERGE: the menu ends inside MhTick, MfRowsTick ran before it: a queued journey would go one tick before the settings that waited for the
    // same closing, which then came into force during the room change. So the queue goes when nothing waits any more (open: its clock must run)
    if (MfOpen() || !MfRowsWait() || MH_SUB == 1) McQueueTick();  // it waits by itself until the menu has gone
#ifdef EDE_HOOKS
    if (g_edy) EdyTick();                      // v3.111.0 EDITOR E5: the editor's trial (edplay.inc; own __try): it waits for the closing too
#endif
}

// ================================================================ the input
static unsigned MhDown(const BYTE *in)
{
    static const struct { BYTE dik, bit; } kKey[] = { { 0x1C, MFI_ENTER }, { 0x9C, MFI_ENTER }, { 0x01, MFI_ESC }, { 0x10, MFI_Q }, { 0x12, MFI_E }, { 0xD3, MFI_DEL }, { 0x23, MFI_H },
                                                      { 0xC8, MFI_KU }, { 0xD0, MFI_KD }, { 0xCB, MFI_KL }, { 0xCD, MFI_KR } };
    static const BYTE kBtn[9] = { MFI_A, MFI_B, MFI_X, MFI_Y, MFI_LB, MFI_RB, MFI_PADREST, MFI_PADREST, MFI_BACK }, kPov[4] = { MFI_PU, MFI_PR, MFI_PD, MFI_PL };
    const DWORD held = MH_PAD[0];
    unsigned d = 0;
    int i;
    for (i = 0; i < (int)(sizeof kKey / sizeof kKey[0]); ++i)
        if (in[0x50 + kKey[i].dik] & 0x80) d |= MFB(kKey[i].bit);
    if (g_mhVk && (GetAsyncKeyState(g_mhVk) & 0x8000)) d |= MFB(MFI_KEY);
    if (*(void *const *)(in + 0xC)) {          // the game's joystick
        for (i = 0; i < 16; ++i)
            if (in[0x180 + i]) d |= MFB(i < 9 ? kBtn[i] : MFI_PADREST);
        for (i = 0; i < 4; ++i)
            if (((const int *)(in + 0x260))[i]) d |= MFB(kPov[i]);
        if (g_omCapY < -600) d |= MFB(MFI_SU);
        if (g_omCapY > 600) d |= MFB(MFI_SD);
        if (g_omCapX < -600 && labs(g_omCapX) > labs(g_omCapY)) d |= MFB(MFI_SL);  // (a slanted push moves the focus, it does not change a value)
        if (g_omCapX > 600 && labs(g_omCapX) > labs(g_omCapY)) d |= MFB(MFI_SR);
    }
    if (!(*(void *const *)(in + 0xC) && in[0x180 + 11])) {  // v3.102.0 STICK: RS Click only puts the window back, whatever the game has on it
        if (held & MH_ACT(0x11)) d |= MFB(MFI_GOK);
        if (held & MH_ACT(1)) d |= MFB(MFI_GBACK);
    }
    if (MH_MOUSE[9]) d |= MFB(MFI_ML);
    if (MH_MOUSE[10]) d |= MFB(MFI_MR);
    if (MH_MOUSE[11]) d |= MFB(MFI_MM);
    return d;
}
static void MhBlankPad(void)                   // held, let go, repeat, both direction words, the sticks and their strengths
{
    int i;
    for (i = 0; i < 13; ++i) MH_PAD[i] = 0;    // 0x1236C30 .. 0x1236C60
}
// v3.102.0 STICK: the right stick's raw axes (+-1000, lRx / lRy, where the game's own look reads it). The pad is the one stick that is physically
// on the right: with swapped sticks the game walks by it, the menu's rows stay on the left one. 0 = not read.
static int MhRightStick(const BYTE *in, long *x, long *y)
{
    LONG js[0x110 / 4];                        // DIJOYSTATE2
    void **const dev = *(void **const *)(in + 0xC);
    if (!dev) return 0;
    memset(js, 0, sizeof js);
    if (FAILED(((HRESULT(__stdcall *)(void *, DWORD, void *))(*(void ***)dev)[9])(dev, sizeof js, js))) return 0;
    *x = js[3], *y = js[4];
    return OmRawOk(*x, *y);
}
static void MhStickPoll(const BYTE *in)
{
    long rx = 0, ry = 0;
    float x = 0.0f, y = 0.0f;
    const int has = MhRightStick(in, &rx, &ry), pushed = has && OmLookMap(rx, ry, OM_LOOK_DZ, &x, &y);
    const int down = *(void *const *)(in + 0xC) && in[0x180 + 11];  // RS Click (buttoncfg.inc's order)
    if (MfStickStep(&g_mhStick, has, pushed, x, y, down)) g_mhIn.home = 1;
    g_mhIn.sx = g_mhStick.x, g_mhIn.sy = g_mhStick.y;
    if (g_mhStick.x != 0.0f || g_mhStick.y != 0.0f) g_mhIsPad = 1, g_mhMouseOn = 0;
}
#ifdef EDE_HOOKS
#include "editor.inc"  // v3.111.0 EDITOR E3: the in-game editor: a mode of this menu (its overlay, its input, its ways out)
#include "editor_light.inc"
#endif
static void MhPoll(void)
{
    const unsigned now = GetTickCount();
    const int front = InFront(), st = g_mhSt.st;
    BYTE *const in = *(BYTE *volatile *)0x6E8EA4;
    unsigned down, press = 0, live;
    int vk, back;
    if (!in) return;
    down = front ? MhDown(in) : 0;
    vk = g_mhVk && (GetAsyncKeyState(g_mhVk) & 0x8000) != 0;
    back = front && (down & MFB(MFI_BACK)) != 0;
    if (st != MFS_OPEN) {
        MfKeysDead(&g_mhKeys);                 // whatever is down when it opens does nothing in it until it was let go
        MfStickDead(&g_mhStick);               // v3.102.0 STICK
        if (g_mhMute.on) {                     // the closing press: the game sees nothing before it was let go
            g_mhMuteBy &= down & ~MFB_STICK;
            if (now - g_mhMuteT0 >= MH_MUTE_MS) {
                g_mhMute.on = 0;
                Log("floating menu: a control stayed down for 10 s after closing (%08X): the game gets its input back", g_mhMuteBy);
            }
            if (MfMuteStep(&g_mhMute, g_mhMuteBy != 0)) {
                MhBlankPad();
                MhBlankMouse();
            }
        }
    }
    // ---- the ways in
    if (vk && !g_mhVkWas && front && st == MFS_CLOSED && !g_mhMute.on &&
        !((GetAsyncKeyState(VK_CONTROL) | GetAsyncKeyState(VK_MENU) | GetAsyncKeyState(VK_SHIFT)) & 0x8000)) MhAsk(MFQ_KEY);
    g_mhVkWas = vk;
    if (g_mhPadHold) {
        if (MfHoldStep(&g_mhHold, back, st == MFS_CLOSED && !g_mhMute.on && (SkNotLive() == NULL || MhTextNow()), now)) g_mhBackEat = 2, MhAsk(MFQ_PAD);
        if (g_mhBackEat) {                     // its let-go would open the map (or what Back is bound to) after a refusal
            MH_PAD[1] &= ~(MH_ACT(2) | MH_ACT(3) | MH_ACT(4));
            if (!back) --g_mhBackEat;
        }
    }
    if (g_mhSt.st != MFS_OPEN) return;
    // ---- open: the controls for MhFrame's next step, nothing for the game
#ifdef EDE_HOOKS
    if (g_edeOn) {                             // v3.111.0 EDITOR E3
        EdePoll(in, now, front);
        MhBlankPad();
        return;
    }
#endif
    if (!front) {
        MfKeysDead(&g_mhKeys);
        MfStickDead(&g_mhStick);               // v3.102.0 STICK
        memset(&g_mhIn, 0, sizeof g_mhIn);
        MhBlankPad();
        return;
    }
    live = MfKeysStep(&g_mhKeys, down, &press);
    g_mhIn.live = live, g_mhIn.press |= press;
    {
        const float x = *(volatile float *)&MH_MOUSE[7] * FxW(), y = *(volatile float *)&MH_MOUSE[8] * FxH();
        const int moved = (MH_MOUSE[1] & 3) != 0 && x == x && y == y && (fabsf(x - g_mhIn.mx) > 0.5f || fabsf(y - g_mhIn.my) > 0.5f);
        if (x == x && y == y) g_mhIn.mx = x, g_mhIn.my = y;
        if (MH_MOUSE[1] & 4) g_mhIn.wheel += MfWheelTurn(&g_mhWheel, MH_MOUSE[4]);
        if (moved) g_mhIn.moved = 1;
        if (moved || g_mhIn.wheel || (press & MFB_MOUSE)) g_mhMouseT = now, g_mhIsPad = 0, g_mhMouseOn = 1;
    }
    if (press & MFB_PAD) g_mhIsPad = 1, g_mhMouseOn = 0;
    if (press & MFB_KEYS) g_mhIsPad = 0, g_mhMouseOn = 0;
    if (now - g_mhMouseT > 3000 && !(live & MFB_MOUSE)) g_mhMouseOn = 0;
    MhStickPoll(in);                           // v3.102.0 STICK
    g_mhIn.mouse = g_mhMouseOn;
    MhBlankPad();                              // (the mouse block stays: the game hides its pointer by itself after 180 still frames)
}
static void MfPoll(void)
{
    if (!g_mhOn || MhAway()) return;           // v3.115.0 X2
    __try {
        MhPoll();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        const DWORD code = GetExceptionCode();
        g_mhMute.on = 0;
        if (!g_mhOff) MhOff("reading the input", code);
    }
}

// ================================================================ a frame of the open menu (the overlay's callback)
static void MhIniPut(const char *key, int v)
{
    char s[16];
    sprintf_s(s, sizeof s, "%d", v);
    if (!g_iniFallback && !WritePrivateProfileStringA("Menu", key, s, g_iniPath)) Log("floating menu: [Menu] %s could not be saved (error %lu)", key, GetLastError());
}
static void MhPlacePut(void) { MhIniPut("PosX", (int)(g_mhUi.px * 1000.0f + 0.5f)), MhIniPut("PosY", (int)(g_mhUi.py * 1000.0f + 0.5f)); }
static void MhPlaceFlush(void) { if (g_mhPlaceDirty) g_mhPlaceDirty = 0, MhPlacePut(); }  // v3.102.0 STICK
// v3.102.0 STICK: each step of the open menu. The file is written when the stick is let go, not while it moves
static void MhStickStep(const MfInput *in, MfGeo *g, unsigned now)
{
    LARGE_INTEGER t;
    float dt;
    QueryPerformanceCounter(&t);
    dt = g_mhMoveF.QuadPart > 0 ? (float)((double)(t.QuadPart - g_mhMoveT.QuadPart) / (double)g_mhMoveF.QuadPart) : 0.0f;
    g_mhMoveT = t;
    if (g_mhUi.grab || g_mhUi.hide) return;    // a drag has the window; a hidden one stays
    if (in->home) {
        g_mhUi.px = MF_POSX_DEF / 1000.0f, g_mhUi.py = MF_POSY_DEF / 1000.0f, g_mhPlaceDirty = 1;
        MhPlaceFlush();
        MhSound(0x9C40, now, 0);
    } else if (MfStickMove(g, (int)FxW(), (int)FxH(), in->sx, in->sy, dt, &g_mhUi.px, &g_mhUi.py)) g_mhPlaceDirty = 1;
    else if (in->sx == 0.0f && in->sy == 0.0f) MhPlaceFlush();
    MhGeo(g);                                  // the pointer is tested against the window where it stands now
}
// v3.91 ROWS: the Menu Size row (menurows.inc). While the pointer is over the window it grows or shrinks about the pointer (as far as the
// picture lets it); the place then is saved with the size.
static int MfSizeGet(void) { return g_mhSize; }
static void MfSizeApply(int size, int save)
{
    static int s_moved;
    MfGeo was, g;
    const int over = size != g_mhSize && MfOpen() && MhGeo(&was) && MfIn(&was.win, g_mhIn.mx, g_mhIn.my);
    g_mhSize = size;
    if (over && MhGeo(&g) && was.u > 0.0f && g.u != was.u) {
        const float k = g.u / was.u;
        MfPlaceOf((int)FxW(), (int)FxH(), &g, g_mhIn.mx - (g_mhIn.mx - was.win.x) * k, g_mhIn.my - (g_mhIn.my - was.win.y) * k, &g_mhUi.px, &g_mhUi.py);
        s_moved = 1;
    }
    if (!save) return;
    MhIniPut("Size", size);
    if (s_moved) s_moved = 0, MhPlacePut();
}
// v3.97.0 ROWS: the open page's list is built again. A row is known by its place in memory, so the chosen one, the one that is being changed or dragged
// and the one that asks stay the same rows wherever they stand now
static void MhRebuild(int moved)
{
    MfUi *const ui = &g_mhUi;
    int *const at[4] = { &ui->focus, &ui->edit.row, &ui->grabRow, &ui->ask };
    const MfRow *r[4];
    unsigned id[4];
    MfGeo g;
    int i, k, ask;
    for (k = 0; k < 4; ++k) r[k] = *at[k] >= 0 && *at[k] < g_mhPage.n ? g_mhPage.rows[*at[k]] : NULL, id[k] = PaPIdOf(r[k]);  // v3.102.0 PLAYAS: + the being's number: its rows change their places
    MfPageBuild(ui->page);
    MhLoad(moved);
    for (k = 0; k < 4; ++k) {
        for (i = 0; i < g_mhPage.n && (!r[k] || (id[k] ? PaPIdOf(g_mhPage.rows[i]) != id[k] : g_mhPage.rows[i] != r[k])); ++i) {}  // v3.102.0 PLAYAS
        if (k) *at[k] = i < g_mhPage.n ? i : -1;
        else if (i < g_mhPage.n) ui->scroll += i - ui->focus, ui->focus = i;  // (it stays where it is on the screen)
    }
    if (ui->grabRow < 0 && (ui->grab == MFH_TRACK || ui->grab == MFH_DIAL)) ui->grab = 0;
    ask = ui->ask;
    if (MhGeo(&g)) MfUiFit(ui, &g_mhPage, &g);
    ui->ask = ask;
}
static void MhFrameC(void)
{
    const unsigned now = GetTickCount();
    const int first = MfStStart(&g_mhSt), front = InFront();
    MfInput in;
    MfGeo g;
    int ev = 0;
    if (g_mhSt.st != MFS_OPEN) {               // never seen: the overlay runs and we do not know of it: it must not stay up
        if (!MhTextBack() && MhOwn() && MH_SUB == 1) ((MhFn0)0x4F8E60)();
        return;
    }
    if (first) {
        g_mhDrawT = now;
        g_mhLive = MfLiveEnter();
        LogV("floating menu: open, page %d, %s", g_mhUi.page, g_mhLive ? "the living picture" : "the frozen photo");
    }
    MhFreeze();                                // v3.91.2 MTEXT
    if (g_mhHers && !PrwOn()) g_mhCloseSoon = 1;  // v3.115.0 X2: she went away under it (a fault in her dll): there is nothing left to show
    in = g_mhIn;
    g_mhIn.press = 0, g_mhIn.wheel = g_mhIn.moved = g_mhIn.home = 0;
#ifdef EDE_HOOKS
    if (g_edeOn) {                             // v3.111.0 EDITOR E3: the editor in the window's place
        g_mhStepT = now;
        if (EdeFrame(front)) ev = MFE_CLOSE;
    } else
#endif
    if (!front) {
        if (g_mhFrontWas) MfUiDrop(&g_mhUi, now), MhPlaceFlush();
        g_mhFrontWas = 0, g_mhStepT = now;
    } else if (MhGeo(&g)) {
        g_mhFrontWas = 1;
        MhStickStep(&in, &g, now);              // v3.102.0 STICK
        ev = MfUiStep(&g_mhUi, &g, &g_mhPage, &in, (int)FxW(), (int)FxH(), now);
        if (ev & MFE_ACT) {
            const MfRow *const r = g_mhPage.rows[g_mhUi.act];
            if (MfRowAct(r)) ev |= MFE_S_OK | MFE_LIST;
            else ev |= MFE_S_DENY;
        }
        if (g_mfRefused) {                     // v3.97.0 ROWS: a value was not taken (its setter has said why): also at the end of a drag
            g_mfRefused = 0, ev |= MFE_S_DENY;
            if (g_mhUi.grab == MFH_TRACK) g_mhUi.grab = 0;
        }
        if (MfRowsHers(g_mhUi.page) || (g_mhUi.page == MFP_ENEMIES && PaThere())) {  // v3.97.0 ROWS  // v3.102.0 PLAYAS
            const int moved = !(ev & MFE_PAGE) && MfRowsMoved(g_mhUi.page);
            if (moved || (ev & (MFE_PAGE | MFE_LIST)) == MFE_LIST) MhRebuild(moved), ev &= ~MFE_LIST;
        }
        if (ev & (MFE_PAGE | MFE_LIST)) {
            const int ask = g_mhUi.ask;
            if (ev & MFE_PAGE) MfRowsFresh();  // v3.97.0 ROWS
            MfPageBuild(g_mhUi.page);
            MhLoad((ev & MFE_PAGE) != 0);
            if (MhGeo(&g)) MfUiFit(&g_mhUi, &g_mhPage, &g);
            if (!(ev & MFE_PAGE)) g_mhUi.ask = ask < g_mhPage.n ? ask : -1;
        }
        if (ev & MFE_PLACE) g_mhPlaceDirty = 0, MhPlacePut();
        if ((ev & (MFE_S_DENY | MFE_ACT)) == MFE_S_DENY && g_mhUi.focus >= 0 && g_mhUi.focus < g_mhPage.n) {  // v3.88 T: a press on a grey action: the log says why
            const MfRow *const r = g_mhPage.rows[g_mhUi.focus];
            if (PaPIdOf(r)) PaPDenied(r);  // v3.102.0 PLAYAS
            else if (r->kind == MF_ACTION || r->kind == MF_ITEM) McDenied(r->arg >> 16, MrIdxOf(r->arg), NULL);
        }
        if (ev & MFE_S_DENY) MhSound(0x9C44, now, 0);
        else if (ev & MFE_S_OK) MhSound(0x9C48, now, 0);
        else if (ev & (MFE_S_SET | MFE_S_MOVE)) MhSound(0x9C40, now, 1);
        MfAnimStep(&g_mhAn, &g_mhUi, &g_mhPage, (float)(now - g_mhStepT) * 0.001f);
        g_mhStepT = now;
    }
    if (!(ev & MFE_CLOSE) && !g_mhCloseSoon) return;
    if (ev & MFE_CLOSE) MhSound(0x9C42, now, 0);
    g_mhCloseSoon = 0;
    MfUiDrop(&g_mhUi, now);                    // writes what is changed
    MhPlaceFlush();                            // v3.102.0 STICK
    MfStLeave(&g_mhSt);
    MhMuteStart(now);
    if (g_mhText) {                            // v3.91.2 MTEXT: MhTextBack at the next tick: in this one the press is still there
        LogV("floating menu: closed after %u ms: the game's text goes on", now - g_mhOpenT);
        return;
    }
#ifdef EDE_HOOKS
    EdeEnd("the menu closed");                 // v3.111.0 EDITOR E3: (a queued row's MfCloseSoon: not by its own way out)
#endif
    MfLiveLeave();                             // in the same tick as the leave call (menulive.inc); MfRepair does the rest at the next tick
    ((MhFn0)0x4F8E60)();                       // sub-mode 8; the next tick is play again
    LogV("floating menu: closed after %u ms", now - g_mhOpenT);
}
static void __cdecl MhFrame(void)
{
    __try {
        MhFrameC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        MhOff("its frame", GetExceptionCode());
    }
}

// ================================================================ the drawing
static void MhCaps(MfView *v)
{
    static const char *const kKeyWord[MFK_N] = { "Enter", "Del", "Q", "E", "Esc", "H" };
    static const BYTE kBtn[MFK_N] = { 0, 3, 4, 5, 1, 2 };  // A Y LB RB B X, by the pad's own names (buttoncfg.inc)
    const int fam = g_padFam > 0 && g_padFam < PADFAM_N ? g_padFam : 1;
    int i;
    for (i = 0; i < MFK_N; ++i) v->cap[i] = g_mhIsPad ? kPadBtn[fam][kBtn[i]] : kKeyWord[i];
    v->move = g_mhIsPad ? "R Stick" : NULL;    // v3.102.0 STICK
}
// v3.90 HUD: the HUD's own look for a sample: HUD Style and its colours, under the filter the window wears
static void MhHudLook(const HstLook *l, float opacity, HstLook *o)
{
    HstPick pick;
    float fsK = 1.0f;
    HstVisionNow(&fsK);
    pick.style = g_mhPicStyle;                 // (the style on screen while a new one is baked)
    pick.colMain = HudRowGet(HUDR_COLOUR), pick.colLine = HudRowGet(HUDR_LINE), pick.colRing = HudRowGet(HUDR_RING);
    pick.opacity = opacity, pick.bright = HudHiddenNow()->bright;
    HstLookMake(o, &pick, l->vision, fsK);
    o->cells = l->cells;
}
// v3.87 MERGE2A: the HUD page's sample: unit U3's plus in a box, with the rows as they stand now and a small loop of its own (MfSampleAt)
#include "menupv_menu.inc"  // v3.88 P: the other samples: the chosen row's
static void MhSample(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1)
{
    const unsigned now = GetTickCount(), gap = now - g_mhHplT;
    HstLook look;
    HplTick t;
    HplIn in;
    if (MhPvSample(b, l, x0, y0, x1, y1)) return;  // v3.88 P: Curse Meter, the enemies' bars, Style Stock (no plus)
    MhHudLook(l, HudOpacMul(HudRowGet(HUDR_OPAC)), &look);  // v3.90 HUD: (the window's look has the Flat style)
    memset(&t, 0, sizeof t);
    if (gap > 1000) memset(&g_mhHpl, 0, sizeof g_mhHpl);  // (the page was not up: from the start)
    else t.dt = (float)(gap > 100 ? 100 : gap) * 0.001f;
    g_mhHplT = now;
    MfSampleAt((float)(MhPvMs(now) % (unsigned)(MF_SAMPLE_S * 1000.0f)) * 0.001f, &t.health, &t.charge, &t.regenOn);  // v3.91 LOOK: the chosen row starts the loop
    t.maxHp = 100.0f, t.style = look.style, t.chargeMode = HudRowGet(HUDR_CHARGE), t.regenMode = HudRowGet(HUDR_REGEN);
    HplStep(&g_mhHpl, &t);
    HplRest(&in, t.health, t.charge);
    HplTake(&in, &g_mhHpl);
    in.hid = *HudHiddenNow();
    HplSample(b, &look, x0, y0, x1, y1, &in);
    PvwLabel(b, l, MPV_PLUS, x0, y0, x1, y1);  // v3.88 P
}
static void MhDraw(void)
{
    static HstBatch b;
    static int s_lost;
    void *const dev = DEV;
    const unsigned now = GetTickCount();
    float fsK = 1.0f;
    int vision;
    HstPick pick;
    HstLook look;
    MfView v;
    MfGeo g;
    if (!dev) return;
    pick.style = HudRowGet(HUDR_STYLE);
    pick.colMain = HudRowGet(HUDR_COLOUR), pick.colLine = HudRowGet(HUDR_LINE), pick.colRing = HudRowGet(HUDR_RING);
    pick.opacity = 1.0f, pick.bright = HudHiddenNow()->bright;
    if (pick.style <= HSS_STOCK || pick.style >= HSS_N) pick.style = HSS_GLASS;
    HstWant(HSU_MENU, 1, pick.style);          // every frame from the title on: the pictures are baked and uploaded before the first opening
    memset(&look, 0, sizeof look);
    look.cells = HstCells(dev, &pick);         // (it may set the pick to the style that is still on screen)
    g_mhPicStyle = pick.style;                 // v3.90 HUD
    if (g_mhSt.st != MFS_OPEN || !g_mhSt.started) return;
    if (g_mhUi.hide) { g_mhDrawT = now; return; }
    if (!FxOnBackBuffer(dev) || !MhGeo(&g)) return;
    vision = HstVisionNow(&fsK);
    {
        const int cells = look.cells;
        // v3.90 HUD (the user, 2026-12-25): the window is Flat, whatever HUD Style says; its colours still follow the HUD's, and the special filters
        // theme it. Flat needs no picture of its own: icons, dot and letters lie at one place in every style's sheet (hudstyle_sim.h HstAtlasPm)
        pick.style = HSS_FLAT;
        HstLookMake(&look, &pick, vision, fsK);
        look.cells = cells;
    }
#ifdef EDE_HOOKS
    if (g_edeOn) {                             // v3.111.0 EDITOR E3: over the finished picture and its filters, as the window
        HstBegin(&b, g_mhVtx, MF_VTX, FxW(), FxH());
        EdeLightDraw(dev);
        EdeDraw(&b, &look, HstFontNow(), now);
        if (b.lost && !s_lost++) LogAnomaly("editor", "%d triangles did not fit (%d vertices, %d segments)", b.lost, b.n, b.nseg);
        look.style = g_mhPicStyle;
        if (HstDraw(dev, &b, &look)) g_mhDrawT = now;
        return;
    }
#endif
    memset(&v, 0, sizeof v);
    v.g = &g, v.p = &g_mhPage, v.ui = &g_mhUi, v.an = &g_mhAn;
    v.sample = MhSample;
    v.wait = MfRowNote;                        // v3.97.0 ROWS
    v.word = MhWord;                           // v3.91 LOOK
    v.note = g_mhSayT && (int)(g_mhSayT - now) > 0 ? g_mhSay : NULL;
    v.t = (float)((now - g_mhOpenT) % 3600000u) * 0.001f;
    MhCaps(&v);
    HstBegin(&b, g_mhVtx, MF_VTX, FxW(), FxH());
    MhPvBeside(&b, &look, &g, v.t);            // v3.88 P: the HUD page's box when the window has no room for it
    MfPaint(&b, &look, HstFontNow(), &v);
    if (b.lost && !s_lost++) LogAnomaly("floating menu", "page %d: %d triangles did not fit (%d vertices, %d segments)", g_mhUi.page, b.lost, b.n, b.nseg);
    look.style = g_mhPicStyle;                 // v3.90 HUD: whose sheet the triangles were made for: HstDraw takes no other style's
    if (HstDraw(dev, &b, &look)) g_mhDrawT = now;
}
static void MfDraw(void)
{
    g_mhDrawn = 1, PrwTick();                  // v3.97.0 ROWS: every frame: the pause, Options and the title have no tick
    if (!g_mhOn || g_mhOff || MhAway()) return;  // v3.115.0 X2
    __try {
        MhDraw();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        MhOff("drawing it", GetExceptionCode());
    }
}
static void MfSayDraw(int above)               // quicksave.inc QsFrame: the notice in play, over Quick Save's line when that is up
{
    typedef void(__cdecl *Text)(int, int, int, int, int, int);
    const int y = above ? 364 : 392;
    if (!g_mhSayT) return;
    if ((int)(g_mhSayT - GetTickCount()) <= 0) { g_mhSayT = 0; return; }
    if (MfOpen()) return;                      // (the open menu shows it in its bottom line)
    ((void(__cdecl *)(int))0x556A50)(8);       // shadow: palette 8
    ((Text)0x50B5B0)(-1, (int)(ULONG_PTR)g_mhSayEnc, 256 + 2, y + 2, 1, 0);
    ((void(__cdecl *)(DWORD))0x556A90)(0x808080);
    ((Text)0x50B5B0)(-1, (int)(ULONG_PTR)g_mhSayEnc, 256, y, 1, 0);
}

// ================================================================ install (Init, after every other module: their keys are known)
static float MhPlaceIni(const char *key, int def)  // v3.102.0 STICK: a value that is not a number is the default, not the left / top edge
{
    char s[32];
    IniStr("Menu", key, s, sizeof s);
    return MfPlaceRead(s, def);
}
static void MfInstall(void)
{
    static const Site kSite[] = {
        { 0x4F8DD0, { 0xA1, 0x50, 0xBF, 0x07, 0x01, 0x85, 0xC0 }, 7 },  // may an overlay open
        { 0x4F8E40, { 0xA1, 0x54, 0xBF, 0x07, 0x01, 0x85, 0xC0 }, 7 },  // its callback
        { 0x4F8E60, { 0xE8, 0x8B, 0xA3, 0xF0, 0xFF }, 5 },              // leave
        { 0x4F8B80, { 0x33, 0xC0, 0x50, 0xA3, 0x54, 0xBF, 0x07, 0x01 }, 8 },  // the words back to nothing
        { 0x55A160, { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x74, 0x14 }, 8 },  // the photo
        { 0x56E960, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08 }, 6 },        // the sound's pause
        { 0x4F5070, { 0xC6, 0x05, 0x30, 0x9C, 0x07, 0x01, 0x01 }, 7 } };  // the HUD on
    char key[32];
    const char *why = NULL;
    int i, keep;
    if (g_exe != (HMODULE)0x400000) return;
    if (!IniInt("Menu", "Enabled")) {
        Log("floating menu: off ([Menu] Enabled=0)");
        g_mhHers = 1, g_mfOne = MFP_EILEEN;    // v3.115.0 X2
    } else {
        IniStr("Menu", "Key", key, sizeof key);
        g_mhVk = QsKey(key, _stricmp(key, "Off") ? VK_F8 : 0);
        g_mhPadHold = IniInt("Menu", "PadHold") != 0;
    }
    g_mhSize = MfSizeSet(IniInt("Menu", "Size"));
    MfUiInit(&g_mhUi, MhPlaceIni("PosX", MF_POSX_DEF), MhPlaceIni("PosY", MF_POSY_DEF));  // v3.102.0 STICK
    if (g_mhHers) g_mhUi.page = g_mfOne;       // v3.115.0 X2
    keep = IniInt("Menu", "KeepCheats");
    for (i = 0; i < (int)(sizeof kSite / sizeof kSite[0]) && !why; ++i)
        if (!SiteOk(&kSite[i])) why = "the game's overlay code is not the stock one";
    if (!why && !g_qsTickOn) why = "the game tick's hook is not in";
    if (!why && !g_omReady) why = "the input poll's hook is not in";
    if (g_mhHers) {                            // v3.115.0 X2: perows.inc says why, and only beside Playable Eileen
        g_mhHersNo = why, g_mhOn = !why;       // (MfRowsInit is not called: no row of ours is there)
        return;
    }
    if (why) {
        LogAnomaly("floating menu", "not available: %s", why);
        return;
    }
    if (g_mhVk && (g_mhVk == g_qsSaveVk || g_mhVk == g_qsLoadVk || g_mhVk == g_fxKeyVk || g_mhVk == g_skVk || g_mhVk == VK_F6 || g_mhVk == VK_F7 || g_mhVk == VK_F12)) {
        Log("floating menu: the key %s has another use already: the menu opens by Back held or the pause menu", key);  // (the older setting stays as it was)
        g_mhVk = 0;
    }
    MfRowsInit();
    g_mhOn = 1;
    Log("floating menu: ready: key %s, Back held %s, size %d %%%s, Keep Cheats %s", g_mhVk ? key : "none", g_mhPadHold ? "on" : "off", MfSizeNow(g_mhSize, 720),
        g_mhSize ? "" : " (125 below 720 lines)", keep ? "on" : "off");
}
