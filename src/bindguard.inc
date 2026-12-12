// ================================================================ v3.66 IN366: Button Config live bindings + the menu guard
// staging/v365_next/input/DESIGN.md r1 section 1 (Issue 10; Codex r2a INPUT-R2A-001..004). Included by sh4windowmod.c
// after buttoncfg.inc. Pure part: bindguard_sim.h (test\bindguard_sim_test.c). GOG v7 VAs (stock exe md5 15a85581).
//
// The game applies Button Config only when it is left (0x518680: input.ini saved, then re-read through drc.dll into the
// live tables), so inside the screen the old bindings drive the menus, and a capture can leave Enter / Cancel / the
// directions with no button at all (menu_517560.c:540-559, 639-691).
//   L   [Input] LiveBindings (1): the screen's one call 0x526C98 (`E8 93 1B FF FF`, call MenuButtonConfigScreen 0x518830,
//       after `68 D0 1A 09 01` push cfg; the caller pops it at 0x526C9D) -> call BgScreen: the stock screen first, then,
//       in this visit's run step (fade +0x1C8 == 0 after this visit's 0x517DA0 set it to 0x80), every edited row is
//       written into the live tables gInputButtonKeys 0x5FF2E0 / gInputButtonPads 0x5FF358 the same frame; a changed
//       slot's bits are cleared in InputDI (+0x10 / +0x14, stick +0x38 / +0x44) so nothing stays held, and the polls are
//       muted until two polls in a row have nothing down (a just-bound button never fires on its release).
//   G1  [Input] MenuGuard (1): Up, Down, Left, Right, Enter and Cancel never lose their last pad button nor their last key
//       (a row emptied by a capture gets it back, shared).
//   G2  MenuGuard: in menus only (title, Load, Options; the pause and its screens; Game Over / results / the end save), A /
//       B, the D-pad, the left stick and LB / RB, and Return / Escape / the arrows / Q / E always confirm, go back, move and
//       turn pages, unless the control's own binding gives it an action the screen also reads (no double trigger, an A <->
//       B swap is kept). BgMenuTick, from Refined's OmniSticks (0x5543C0, after the stock 0x553D20, before the game builds
//       its direction words): data only, ORed into gPad held / pressed (0x1236C30 / 0x1236C34).
//       v3.66 FIX1B R8: the left stick has its own bits and edge (bindguard_sim.h BgStickForce): a push the game's own
//       stick (or a binding) takes over is dropped without a release edge, and the Map (it reads the stick itself) gets no
//       forced stick, so no screen sees our edge on top of its own stick step.
//   G3  MenuGuard: each locked action with no pad code / key in the live tables gets its reserved pad code / stock key, in
//       memory (every poll: also after Button Config's exit and drc.dll's reload of a hand-edited input.ini).
//   G4  MenuGuard: on a visit's entry, a locked row the file left blank shows the repaired binding (yellow: changed), and
//       the game's own exit saves it to input.ini.
#include "bindguard_sim.h"

#define BG_CFG ((BYTE *)0x108F4D8)            // Button Config's object (ButtonConfig, 0x1D0 bytes)
#define BG_EKEYS ((int *)(BG_CFG + 0x18))     // edit.keys[27]
#define BG_EPADS ((int *)(BG_CFG + 0x84))     // edit.pads[27]
#define BG_FADE (*(volatile int *)(BG_CFG + 0x1C8))
#define BG_WAIT (*(volatile int *)0x108F960)  // waiting for a key or pad button
#define BG_LKEYS ((int *)0x5FF2E0)            // gInputButtonKeys[29]
#define BG_LPADS ((int *)0x5FF358)            // gInputButtonPads[29]
#define BG_KEYCODES ((const int *)0x5FF4B0)   // gInputKeyCodes[0x90]
#define BG_PADCODES ((const int *)0x5FF6F0)   // gInputPadCodes[0x2D]
#define BG_MASK ((const volatile unsigned *)0x107A1A0)  // gInputActionMask[21]
#define BG_PAD ((volatile unsigned *)0x1236C30)        // gPad: held +0, pressed +4, repeat +8; stick[0].strength +0x1C

static volatile LONG g_bgLive = 1, g_bgGuard = 1;  // [Input] LiveBindings / MenuGuard
static int g_bgSiteIn;                    // 0x526C98 -> BgScreen
static int g_bgTablesOk;                  // the exe's name / code tables are the ones bindguard_sim.h knows
static volatile LONG g_bgFault;           // a fault: off for this session
// Button Config's visit (game thread): 0 none, 1 entered (waiting for this visit's load: fade 0x80), 2 loaded
static int g_bcState, g_bcActive, g_bcSeed, g_bcPrevWait, g_bcOpen;
static DWORD g_bcLastTick;
static int g_bcPrevKeys[BG_ROWS], g_bcPrevPads[BG_ROWS];
static BgMute g_bgMute;
static unsigned g_bgFold;                 // last poll's forced bits (the release edge)
static unsigned g_bgSold;                 // v3.66 FIX1B R8: last poll's forced stick bits (their own edge: BgStickForce)
static int g_bgMapTold;                   // v3.66 FIX1B R8: the Map's "no forced stick" line was written
static LONG g_bgCapSeen;                  // OmniSticks' capture sequence last seen (a fresh raw left stick)
static int g_bgCtxTold[3];
static volatile LONG g_bgQLive, g_bgQGuard, g_bgQRepair, g_bgQBad, g_bgQForce;
static DWORD g_bgApplied, g_bgGuarded, g_bgRepaired, g_bgForced;  // session counts

static const char *BgKeyName(int code)  // the few keys the log names; others by DIK code
{
    switch (code) {
    case 0x01: return "Escape";
    case 0x1C: return "Return";
    case 0xC8: return "Up arrow";
    case 0xD0: return "Down arrow";
    case 0xCB: return "Left arrow";
    case 0xCD: return "Right arrow";
    }
    return NULL;
}
static void BgCodeText(char *s, size_t n, int code, int pad)
{
    const char *k = pad ? NULL : BgKeyName(code);
    if (k) strcpy_s(s, n, k);
    else sprintf_s(s, n, pad ? "pad %04X" : "key %02X", code & 0xFFFF);
}

// ---------------------------------------------------------------- L / G1 / G4: the screen wrapper
static void BgClearHeld(unsigned slots)  // no changed action stays held, no edge is invented
{
    BYTE *const in = *(BYTE *volatile *)0x6E8EA4;
    int r;
    if (!in) return;
    for (r = 0; r < BG_SLOTS; ++r) {
        if (!(slots >> r & 1)) continue;
        if (r < 21) {
            *(volatile unsigned *)(in + 0x10) &= ~(1u << r);
            *(volatile unsigned *)(in + 0x14) &= ~(1u << r);
        } else {
            *(volatile unsigned *)(in + 0x38) &= ~(1u << (r - 21));
            *(volatile unsigned *)(in + 0x44) &= ~(1u << (r - 21));
        }
    }
}
static void BgLogRows(const char *what, unsigned done, const int *list, int pad)
{
    int k;
    for (k = 0; k < BG_LOCK_N; ++k) {
        char c[24];
        if (!(done >> (pad ? k : k + 8) & 1)) continue;
        BgCodeText(c, sizeof c, pad ? BgCodeOf(BG_PADCODES, BG_PAD_N, list[kBgLockRow[k]]) : BgCodeOf(BG_KEYCODES, BG_KEY_N, list[kBgLockRow[k]]), pad);
        if (LogQuota(&g_bgQGuard, 40))
            Log("menu guard: %s: %s keeps %s %s (menu rows always keep a button and a key)", what, kBgLockName[k], pad ? "its pad button" : "its key", c);
    }
}
static void BgLiveApply(void)
{
    int keys[BG_SLOTS], pads[BG_SLOTS], nk[BG_SLOTS], np[BG_SLOTS], r;
    unsigned changed;
    memcpy(keys, BG_LKEYS, sizeof keys);
    memcpy(pads, BG_LPADS, sizeof pads);
    changed = BgLiveFromEdit(BG_EKEYS, BG_EPADS, BG_KEYCODES, BG_PADCODES, keys, pads, nk, np);
    if (!changed) return;
    for (r = 0; r < BG_SLOTS; ++r)
        if (changed >> r & 1) {
            char a[24], b[24];
            if (LogQuota(&g_bgQLive, 60)) {
                if (keys[r] != nk[r]) {
                    BgCodeText(a, sizeof a, keys[r], 0), BgCodeText(b, sizeof b, nk[r], 0);
                    LogV("bindings: %s key %s -> %s (live)", r < 19 ? kBgPamName[r] : kBgPamName[r - 2], a, b);
                }
                if ((pads[r] & 0xFFFF) != np[r]) {
                    BgCodeText(a, sizeof a, pads[r], 1), BgCodeText(b, sizeof b, np[r], 1);
                    LogV("bindings: %s %s -> %s (live)", r < 19 ? kBgPamName[r] : kBgPamName[r - 2], a, b);
                }
            }
            BG_LKEYS[r] = nk[r];
            BG_LPADS[r] = np[r];
        }
    BgClearHeld(changed);
    ++g_bgApplied;
}
static void BgScreenTick(int left)
{
    const DWORD now = GetTickCount();
    int wait, changed;
    if (now - g_bcLastTick > 1000) g_bcState = 0;  // no call for a second: a new visit
    g_bcLastTick = now;
    g_bcOpen = 2;  // read by BgForceTick (the screen is up this frame and the next poll)
    if (left) {    // the game's own exit has saved input.ini and re-read it (Revert too); G3 repairs at the next poll
        g_bcState = g_bcActive = 0;
        return;
    }
    if (g_bcState == 0) {
        g_bcState = 1;
        g_bcActive = 0;
        g_bcSeed = g_bgGuard != 0;
    }
    if (g_bcState == 1) {
        if (BG_FADE == 0x80) g_bcState = 2;  // this visit's 0x517DA0 ran (a stale object never reads 0 here: fade 0x80 first)
        return;
    }
    if (BG_FADE != 0) return;  // not the run step (fading in / out)
    if (!BgEditValid(BG_EKEYS, BG_EPADS)) {
        if (LogQuota(&g_bgQBad, 4)) LogAnomaly("bindings", "Button Config's edit indices are out of range: nothing applied this frame");
        return;
    }
    wait = BG_WAIT != 0;
    if (!g_bcActive) {  // the first frame of the run step
        if (g_bcSeed) {  // G4: locked rows the file left blank show the repaired live binding (saved by the game's exit)
            const unsigned s = BgSeed(BG_EKEYS, BG_EPADS, BG_KEYCODES, BG_PADCODES, BG_LKEYS, BG_LPADS);
            if (s) {
                BgLogRows("seed", s, BG_EPADS, 1);
                BgLogRows("seed", s, BG_EKEYS, 0);
                Log("menu guard: Button Config: the blank menu row(s) above show the repaired binding (yellow); Exit saves them to input.ini");
            }
            g_bcSeed = 0;
        }
        memcpy(g_bcPrevKeys, BG_EKEYS, sizeof g_bcPrevKeys);
        memcpy(g_bcPrevPads, BG_EPADS, sizeof g_bcPrevPads);
        g_bcPrevWait = wait;
        g_bcActive = 1;
    }
    if (g_bgGuard) {  // G1
        const unsigned k = BgGuard(BG_EKEYS, g_bcPrevKeys), p = BgGuard(BG_EPADS, g_bcPrevPads);
        if (k | p) {
            BgLogRows("Button Config", p, BG_EPADS, 1);
            BgLogRows("Button Config", k << 8, BG_EKEYS, 0);
            ++g_bgGuarded;
        }
    }
    changed = memcmp(g_bcPrevKeys, BG_EKEYS, sizeof g_bcPrevKeys) || memcmp(g_bcPrevPads, BG_EPADS, sizeof g_bcPrevPads);
    if (g_bgLive) {
        BgLiveApply();
        if (changed || (g_bcPrevWait && !wait)) BgMuteArm(&g_bgMute);
    }
    memcpy(g_bcPrevKeys, BG_EKEYS, sizeof g_bcPrevKeys);
    memcpy(g_bcPrevPads, BG_EPADS, sizeof g_bcPrevPads);
    g_bcPrevWait = wait;
}
static int __cdecl BgScreen(void *cfg)  // replaces `call 0x518830` at 0x526C98 (cdecl, the caller pops cfg)
{
    const int r = ((int(__cdecl *)(void *))0x518830)(cfg);
    if (g_bgFault || !g_bgTablesOk || (!g_bgLive && !g_bgGuard)) return r;
    __try {
        BgScreenTick(r == 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_bgFault, 1);
        Log("bindings: faulted in Button Config (code %08lX): live bindings and the menu guard are off for this session", GetExceptionCode());
        LogAnomaly("bindings", "the Button Config wrapper faulted: live bindings and the menu guard are off for this session");
    }
    return r;
}

// ---------------------------------------------------------------- G3 / mute / G2: every poll (OmniSticks)
static void BgRepairTick(void)
{
    int keys[BG_SLOTS], pads[BG_SLOTS], k;
    unsigned done;
    for (k = 0; k < BG_LOCK_N; ++k)
        if (!(BG_LPADS[kBgLockSlot[k]] & 0xFFFF) || !BG_LKEYS[kBgLockSlot[k]]) break;
    if (k == BG_LOCK_N) return;  // (the usual case: 12 reads)
    memcpy(keys, BG_LKEYS, sizeof keys);
    memcpy(pads, BG_LPADS, sizeof pads);
    done = BgRepair(keys, pads);
    for (k = 0; k < BG_LOCK_N; ++k) {
        const int r = kBgLockSlot[k];
        char c[24];
        if (done >> k & 1) {
            BG_LPADS[r] = pads[r];
            BgCodeText(c, sizeof c, pads[r], 1);
            if (LogQuota(&g_bgQRepair, 24)) Log("menu guard: repair: %s had no pad button: %s (in memory; Button Config shows it)", kBgLockName[k], c);
        }
        if (done >> (k + 8) & 1) {
            BG_LKEYS[r] = keys[r];
            BgCodeText(c, sizeof c, keys[r], 0);
            if (LogQuota(&g_bgQRepair, 24)) Log("menu guard: repair: %s had no key: %s (in memory; Button Config shows it)", kBgLockName[k], c);
        }
    }
    ++g_bgRepaired;
}
static int BgAnyDown(const BYTE *in)  // the mute's release test: any pad button, the D-pad, a stick bit, the raw left stick, a bound key
{
    int i;
    for (i = 0; i < 128; ++i)
        if (in[0x180 + i]) return 1;  // joyOld.rgbButtons: 1 = down at the last poll
    for (i = 0; i < 4; ++i)
        if (((const int *)(in + 0x260))[i]) return 1;  // pov[4]
    if (*(const unsigned *)(in + 0x38)) return 1;      // stick bits
    if (*(void *const *)(in + 0xC) && (labs(g_omCapX) >= 300 || labs(g_omCapY) >= 300)) return 1;
    for (i = 0; i < BG_SLOTS; ++i) {
        const int k = BG_LKEYS[i];
        if (k > 0 && k < 0x100 && (in[0x50 + k] & 0x80)) return 1;
    }
    return 0;
}
static void BgForceTick(const BYTE *in)
{
    static const struct { int code, src, n; } kPad[8] = {  // src: 0 a pad button (rgbButtons n), 1 the D-pad (pov n)
        { 0x3080, 0, 0 }, { 0x3180, 0, 1 }, { 0x3480, 0, 4 }, { 0x3580, 0, 5 },
        { 0x2001, 1, 0 }, { 0x2003, 1, 2 }, { 0x2004, 1, 3 }, { 0x2002, 1, 1 } };
    static const int kKey[8] = { 0x1C, 0x01, 0x10, 0x12, 0xC8, 0xD0, 0xCB, 0xCD };
    static const int kStick[4] = { 0x0001, 0x0003, 0x0401, 0x0403 };  // the left stick's axis codes (x -, x +, y -, y +)
    const int mode = *(volatile const int *)0x1236D4C, phase = *(volatile const int *)0xFD5C20, overlay = *(volatile const int *)0x1236D54;
    const int ctx = BgContext(mode, phase, overlay), bc = g_bcOpen > 0;
    const LONG seq = g_omCapSeq;
    const int fresh = seq != g_bgCapSeen;
    unsigned consumed, mean[8], f = 0, up, s, sup;  // v3.66 FIX1B R8: + s, sup (the stick's own bits and edge)
    int i;
    g_bgCapSeen = seq;
    if (g_bcOpen > 0) --g_bcOpen;
    if (ctx == BGX_NONE || (bc && BG_WAIT)) {  // not a menu, or Button Config waits for a press
        g_bgFold = 0;
        g_bgSold = 0;  // v3.66 FIX1B R8
        return;
    }
    consumed = BgConsumed(ctx, BG_MASK[0], BG_MASK[1], BG_MASK[0x11]);
    mean[0] = BG_MASK[0x11];                      // confirm (Enter, all three control sets)
    mean[1] = BG_MASK[1] | (bc ? 0x10u : 0);      // back (Button Config reads 0x10 itself)
    mean[2] = 0x1000, mean[3] = 0x4000;           // the pages (MoveLeft / MoveRight)
    mean[4] = 1, mean[5] = 2, mean[6] = 4, mean[7] = 8;  // up, down, left, right
    for (i = 0; i < 8; ++i) {
        const int down = kPad[i].src ? ((const int *)(in + 0x260))[kPad[i].n] != 0 : in[0x180 + kPad[i].n] != 0;
        if (down && mean[i] && !BgSkip(BG_LPADS, kPad[i].code, consumed, mean[i], 1)) f |= mean[i];
    }
    for (i = 0; i < 8; ++i)  // the keys in the same order as mean[]
        if ((in[0x50 + kKey[i]] & 0x80) && mean[i] && !BgSkip(BG_LKEYS, kKey[i], consumed, mean[i], 0)) f |= mean[i];
    // the left stick, raw: only where the game's own stick fallback did not fire (no direction held, strength <= 0.5) and
    // no axis of it is bound to an action the screen reads outside the directions
    // v3.66 FIX1B R8 (bindguard_sim.h BgStickForce): its own bits and edge. Where the game's own stick (strength > 0.5: a
    // code of slots 21 .. 24 is down), a binding or another forced control takes a push over, or on the Map (it reads the
    // stick itself), the forced stick stops WITHOUT a release edge: no extra Map sheet / Yes-No / page step on top of the
    // game's own. A real release (the push back under 0.6) still gives its edge.
    {
        const int game = !(*(volatile const float *)0x1236C4C <= 0.5f);  // (NaN: as before, no forced stick)
        const int self = BgStickSelfRead(mode, *(volatile const int *)0x107BF54, *(volatile const int *)0x1090880);
        const unsigned push = fresh && *(void *const *)(in + 0xC) ? BgStickDirs(g_omCapX, g_omCapY) : 0u;
        for (i = 0; i < 4 && !BgSkip(BG_LPADS, kStick[i], consumed, 0xF, 1); ++i) {}
        s = BgStickForce(push, game, (BG_PAD[0] | f) & 0xF, self, i < 4, &g_bgSold, &sup);
        if (self && push && !game && !((BG_PAD[0] | f) & 0xF) && i == 4 && !g_bgMapTold) {  // once a start, when it held one back
            g_bgMapTold = 1;
            if (LogQuota(&g_bgQForce, 4))
                LogV("menu guard: the Map reads the left stick itself: no forced stick there (the D-pad and the arrows stay forced)");
        }
    }
    up = BgForcedEdge(f, &g_bgFold) | sup;
    f |= s;
    if (!(f | up)) return;
    BG_PAD[0] |= f;
    BG_PAD[1] |= up;
    ++g_bgForced;
    if (!g_bgCtxTold[ctx] && (f & ~(unsigned)*(const unsigned *)(in + 0x10))) {  // a forced bit the binding did not give
        g_bgCtxTold[ctx] = 1;
        if (LogQuota(&g_bgQForce, 4))
            Log("menu guard: first forced input in mode %d phase %d overlay %d (%s): bits %05X", mode, phase, overlay,
                ctx == BGX_MENU ? "a menu" : "the pause or an end screen", f);
    }
}
static void BgMenuTick(void)  // OmniSticks, after the stock 0x553D20 and PwGameTick (game thread, every poll)
{
    BYTE *in;
    if (g_bgFault || !g_bgTablesOk) return;
    __try {
        in = *(BYTE *volatile *)0x6E8EA4;
        if (!in) return;
        if (g_bgGuard) BgRepairTick();
        if (g_bgMute.on && BgMuteStep(&g_bgMute, BgAnyDown(in))) {
            BG_PAD[0] = BG_PAD[1] = BG_PAD[2] = 0;           // held, pressed, repeat
            *(volatile float *)0x1236C4C = 0.0f;              // stick[0].strength: the game's stick fallback stays off
            g_bgFold = 0;
            g_bgSold = 0;  // v3.66 FIX1B R8
            g_bgCapSeen = g_omCapSeq;
            if (g_bcOpen > 0) --g_bcOpen;
            return;
        }
        if (g_bgGuard) BgForceTick(in);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_bgFault, 1);
        Log("bindings: faulted in the poll (code %08lX): live bindings and the menu guard are off for this session", GetExceptionCode());
        LogAnomaly("bindings", "the menu guard's poll faulted: live bindings and the menu guard are off for this session");
    }
}

// ---------------------------------------------------------------- the ini, the install, the session line
// v3.75 IV375 D1-02: one reader at the start and live: any switch word (On / Off / 1 / 0 / Yes / No / True / False); an empty or
// unknown value keeps `was` (at start the default 1) and is logged once (it read as Off at the start, On live before)
static int BgParse(const char *key, const char *buf, int was)
{
    int ok;
    const int v = IvSwitch(buf, was, &ok);
    if (!ok) IniNotUnderstood("Input", key, buf, was ? "1 (on)" : "0 (off)");
    return v;
}
static int BgReadKey(const char *key, int was)  // 0 / 1 (also Off / On / Yes / No / True / False)
{
    char buf[32];
    if (g_iniFallback) IniStr("Input", key, buf, sizeof buf);
    else GetPrivateProfileStringA("Input", key, was ? "1" : "0", buf, sizeof buf, g_iniPath);
    return BgParse(key, buf, was);
}
static void BgIniReread(void)  // OmIniReread (SH4Refined.ini changed while the game runs)
{
    int v;
    if (g_iniFallback) return;
    v = BgReadKey("LiveBindings", (int)g_bgLive);
    if (v != (int)g_bgLive) {
        Log("bindings: [Input] LiveBindings read again: %d (was %d)%s", v, (int)g_bgLive, g_bgSiteIn ? "" : " (the Button Config wrapper is not in: from the next start)");
        InterlockedExchange(&g_bgLive, v);
    }
    v = BgReadKey("MenuGuard", (int)g_bgGuard);
    if (v != (int)g_bgGuard) {
        Log("bindings: [Input] MenuGuard read again: %d (was %d)", v, (int)g_bgGuard);
        InterlockedExchange(&g_bgGuard, v);
        g_bgFold = 0;
        g_bgSold = 0;  // v3.66 FIX1B R8
    }
}
// the exe's tables are the ones bindguard_sim.h knows: the row / pam names, the reserved pad codes and keys indexable
static int BgTablesCheck(void)
{
    const char *const *rows = (const char *const *)0x5FF440, *const *pam = (const char *const *)0x5FF3D0;
    int i;
    __try {
        for (i = 0; i < BG_ROWS; ++i)
            if (!rows[i] || !pam[i] || strcmp(rows[i], kBgRowName[i]) || strcmp(pam[i], kBgPamName[i])) return 0;
        if (pam[BG_ROWS]) return 0;
        for (i = 0; i < BG_LOCK_N; ++i)
            if (BgIndexOf(BG_PADCODES, BG_PAD_N, kBgLockPad[i]) < 0 || BgIndexOf(BG_KEYCODES, BG_KEY_N, kBgLockKey[i]) < 0) return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return 1;
}
static void BgInstall(void)  // Init, after ButtonConfigInstall (and after OmInstall: BgMenuTick runs from OmniSticks)
{
    static const Site kCall = { 0x526C93, { 0x68, 0xD0, 0x1A, 0x09, 0x01, 0xE8, 0x93, 0x1B, 0xFF, 0xFF }, 10 };  // push 01091AD0; call 518830
    {
        char buf[32];
        IniStr("Input", "LiveBindings", buf, sizeof buf);  // (IniStr adds a missing key with its default, as IniInt did)
        g_bgLive = BgParse("LiveBindings", buf, 1);
        IniStr("Input", "MenuGuard", buf, sizeof buf);
        g_bgGuard = BgParse("MenuGuard", buf, 1);
    }
    g_bgTablesOk = BgTablesCheck();
    if (!g_bgTablesOk) {
        Log("bindings: the exe's input name / code tables (005FF3D0, 005FF440, 005FF4B0, 005FF6F0) are not the stock ones: no live "
            "bindings, no menu guard");
        return;
    }
    if (g_bgLive || g_bgGuard) {
        if (!SiteOk(&kCall)) {
            Log("bindings: 00526C98 (call 00518830, Button Config) is not the stock code (another mod?): Button Config applies on "
                "exit (the game's own); the menu guard's repair and forced controls still run");
        } else {
            GpPatch one;
            GpBranch(&one, 0x526C98, 0xE8, BgScreen, 5);
            g_bgSiteIn = GpApplyAll(&one, 1, "bindings");
        }
    }
    Log("bindings: [Input] LiveBindings %d, MenuGuard %d; Button Config wrapper %s (00526C98: edits live at once, menu rows "
        "always keep a button and a key); the menu guard's forced controls and repair %s (from 005543C0, menus only)",
        (int)g_bgLive, (int)g_bgGuard, g_bgSiteIn ? "in" : "not in", g_omReady ? "in" : "OFF (the omni hook 005543C0 is not in)");
}
static void BgSessionLine(void)  // for the merge: loghealth.inc LhSessionEndC
{
    if (g_bgTablesOk)
        LogV("bindings: this session %lu live apply(s), %lu guard restore(s), %lu repair(s), %lu poll(s) with forced menu input",
             g_bgApplied, g_bgGuarded, g_bgRepaired, g_bgForced);
}
