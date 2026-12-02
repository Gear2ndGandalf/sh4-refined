// ================================================================ v3.66 IN366: the Map's glyphs and the Scrap Book shortcut
// staging/v365_next/input/DESIGN.md r1 section 2 (Improvement 1; Codex r2a INPUT-R2A-003). Included by sh4windowmod.c
// after bindguard.inc. Pure part: mapprompt_sim.h (test\mapprompt_sim_test.c). GOG v7 VAs (stock exe md5 15a85581).
//
// The console's Map <-> Scrap Book link is still in the PC exe, switched off: the Map's input 0x51BAD0 has a dead branch
// `if (0x51E7A0() && InputActionPressed(0, 2)) return 3` (to the Scrap Book), the Scrap Book two `.. && ScrapMapAllowed()`
// branches back (0x5204F3, 0x520B13), and 0x51E7A0 returns D_01090888, which no instruction writes. The prompts' second
// line is a leftover whose result is dropped (0x51E32C..0x51E33E on the Map, 0x520C92..0x520CA4 in the Scrap Book).
//   P1 0x51D2F2 `E8 89 E2 FE FF` (MsgDrawAt 0x50B580(0, 0x83, x - 100, y), "Press Action to Zoom in/out") -> MpZoomDraw:
//      the line with the glyph of the pad button bound to action 0 ("[A] Zoom in/out"), raised by 28 when the scrap line
//      shows; the stock line otherwise (font 1, alpha: set by its caller 0x51D2A0)
//   P2 0x51E339 `E8 A2 4D 00 00` (call 0x5230E0 with action 2's mask; result dropped) -> MpScrapDraw: "[Y] To Scrap Book"
//      (action 0x12's own mask, read here: INPUT-R2A-003) at (252, canvas height - 50); returns 0x5230E0(mask)
//   P3 0x1090888 (.bss, read only by 0x51E7A0): 1 while [Input] MapShortcut is on (live), 0 off (the stock state)
//   P4 0x51BB36 imm8 `02` -> `12`: the Map's link reads action 0x12 (Scrap Book) instead of the Map action (that one closes
//      the Map first, so the branch was dead twice over). Stays in while off: with P3 0 the branch is dead as in stock.
//   P5 0x520C9F `E8 3C 24 00 00` (the Scrap Book's leftover with action 2's mask) -> MpToMapDraw: "[RS Click] To Map"
// The code sites are one all-or-nothing set (GpApplyAll), listed in SH4WM_Patches by Poke.
#include "mapprompt_sim.h"

#define MP_ID0 (MSG_V66 + 64)  // X-IN's V66 + 64 .. 95 (BRIEF_BUILD): 64 Off line, 65 On line, 66 unavailable, 67 .. 69 the prompts
enum { MPM_D0, MPM_D1, MPM_NA, MPM_ZOOM, MPM_SCRAP, MPM_TOMAP, MPM_N };
typedef char MpTextsFit[MPM_N <= 32 ? 1 : -1];
static const char *const kMpName[2] = { "0", "1" };
static const char *const kMpWords[3][2] = {  // [prompt] = { after a glyph, without one }
    { "Zoom in/out", NULL },                      // without a glyph: the game's own line (message 0x83)
    { "To Scrap Book", "Press Scrap Book to switch" },
    { "To Map", "Press Map to switch" } };

static volatile LONG g_mpOn = 1;   // [Input] MapShortcut (the row)
static LONG g_mpSnap;              // as Options opened
static int g_mpReady;              // the code sites are in
static int g_mpUnsaved;            // the row's value could not be written to SH4Refined.ini
static LONG g_mpQBad, g_mpQGlyph;
static int g_mpGlyphTold[3] = { -1, -1, -1 };  // per prompt: the icon last logged (-1 none, 0 words)
static BYTE g_txtMp[MPM_N][64];

static const BYTE *MpText(int id)  // MsgText: MSG_V66 + 64 .. 95
{
    const int i = id - MP_ID0;
    return g_txtMp[i >= 0 && i < MPM_N ? i : MPM_NA];
}
static void MpSetLink(void)  // P3 (live): the console's link open while the shortcut is on
{
    *(volatile DWORD *)0x1090888 = g_mpReady && g_mpOn ? 1u : 0u;
}
// action a's pad code / key code in the live tables (its mask's lowest bit = its digital slot)
static int MpPadOf(int a) { return MpPadOfMask(BG_MASK[a], (const int *)0x5FF358); }
static int MpKeyOf(int a)
{
    const int b = MpLowBit(BG_MASK[a]);
    return b < 0 || b > 18 ? 0 : ((const int *)0x5FF2E0)[b];
}
static int MpScrapLine(void)
{
    return MpScrapShown(g_mpReady && g_mpOn, MpPadOf(0x12), MpKeyOf(0x12), MpPadOf(1), MpPadOf(2), MpKeyOf(1), MpKeyOf(2));  // IN366-001: + the keys
}
// composes prompt p (MPM_ZOOM / SCRAP / TOMAP) for the pad button of action a: 1 = a glyph line, 0 = the words (or, for the
// zoom line, the game's own)
static int MpMake(int p, int a)
{
    const int nn = PadIconOfCode(MpPadOf(a)), w = p - MPM_ZOOM;
    if (nn != g_mpGlyphTold[w] && LogQuota(&g_mpQGlyph, 24)) {
        g_mpGlyphTold[w] = nn;
        Log("map prompts: the %s line: %s (icon %02X; [Input] PadGlyphs %d)", w == 0 ? "zoom" : w == 1 ? "To Scrap Book" : "To Map",
            nn ? "a glyph" : "words (no glyph for the bound pad button: glyphs off, a Generic pad or none, or no pad button)", nn, g_padGlyphs);
    }
    if (!nn && !kMpWords[w][1]) return 0;
    if (!MpCompose(g_txtMp[p], sizeof g_txtMp[p], nn, nn ? kMpWords[w][0] : kMpWords[w][1])) return 0;
    return nn != 0 || w != 0;
}
typedef int(__cdecl *MpDraw_t)(int, int, int, int);
static float MpFade(void) { return ((float(__cdecl *)(void))0x51E770)(); }  // MenuMapFadeGetRest: (0x80 - [0x1090884]) / 128
static void MpLine(int p, int y)  // a prompt line at x 252 in font 1, the Map's own alpha (as 0x51D2A0)
{
    const float f = MpFade();
    const int a = (int)(f * 128.0f);
    ((void(__cdecl *)(int))0x556A40)(1);                      // TextSetFont
    ((void(__cdecl *)(int))0x556AE0)(a < 0 ? 0 : a > 0x80 ? 0x80 : a);  // TextSetAlpha
    ((MpDraw_t)0x50B580)(0, MP_ID0 + p, 252, y);
    ((void(__cdecl *)(int))0x556AE0)(0x80);
    ((void(__cdecl *)(int))0x556A40)(0);
}
static int __cdecl MpZoomDraw(int bank, int id, int x, int y)  // P1 (cdecl, 4 arguments, the caller pops)
{
    __try {
        const int yy = MpScrapLine() ? y - 28 : y;
        if (MpMake(MPM_ZOOM, 0)) return ((MpDraw_t)0x50B580)(0, MP_ID0 + MPM_ZOOM, x, yy);
        return ((MpDraw_t)0x50B580)(bank, id, x, yy);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_mpQBad, 4)) Log("map prompts: the zoom line faulted (code %08lX): the game's own", GetExceptionCode());
    }
    return ((MpDraw_t)0x50B580)(bank, id, x, y);
}
static int __cdecl MpScrapDraw(int mask)  // P2 (cdecl, one argument: action 2's mask, not used for the glyph)
{
    __try {
        if (MpScrapLine() && MpMake(MPM_SCRAP, 0x12)) MpLine(MPM_SCRAP, ((int(__cdecl *)(void))0x55A0D0)() - 50);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_mpQBad, 4)) Log("map prompts: the scrap line faulted (code %08lX)", GetExceptionCode());
    }
    return ((int(__cdecl *)(int))0x5230E0)(mask);  // OptionsButtonNameId (stock; the caller drops it)
}
static int __cdecl MpToMapDraw(int mask)  // P5 (cdecl, one argument: action 2's mask = the Map button)
{
    __try {
        if (MpToMapShown(g_mpReady && g_mpOn, MpPadOf(2), MpKeyOf(2), MpPadOf(1), MpPadOf(0x12), MpKeyOf(1), MpKeyOf(0x12)) &&  // IN366-001
            MpMake(MPM_TOMAP, 2))
            MpLine(MPM_TOMAP, ((int(__cdecl *)(void))0x55A0D0)() - 50);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_mpQBad, 4)) Log("map prompts: the To Map line faulted (code %08lX)", GetExceptionCode());
    }
    return ((int(__cdecl *)(int))0x5230E0)(mask);
}

// ---------------------------------------------------------------- the row (Controls > Map Shortcut) and [Input] MapShortcut
static void MpTexts(void)
{
    Encode(g_txtMp[MPM_D0], sizeof g_txtMp[0], OLW_CONTROLS_MAP_SHORTCUT_VD_OFF);
    Encode(g_txtMp[MPM_D1], sizeof g_txtMp[0], OLW_CONTROLS_MAP_SHORTCUT_VD_ON);
    Encode(g_txtMp[MPM_NA], sizeof g_txtMp[0], OLW_NA_GAME);
    Encode(g_txtMp[MPM_ZOOM], sizeof g_txtMp[0], "Zoom in/out");
    Encode(g_txtMp[MPM_SCRAP], sizeof g_txtMp[0], "To Scrap Book");
    Encode(g_txtMp[MPM_TOMAP], sizeof g_txtMp[0], "To Map");
}
static int MpReadKey(const char *buf)  // 0 / 1 (also Off / On); else 1 (logged once per word)
{
    static char s_last[32] = "\x01";
    const int off = !strcmp(buf, "0") || !_stricmp(buf, "Off");
    if (!off && strcmp(buf, "1") && _stricmp(buf, "On") && strcmp(buf, s_last) && LogQuota(&g_mpQBad, 4))
        Log("map prompts: [Input] MapShortcut=%s is not 0 or 1: 1 (on)", buf);
    strcpy_s(s_last, sizeof s_last, buf);
    return !off;
}
static void MpSetLocked(int v, const char *from)  // under GpLock
{
    const int was = g_mpOn != 0;
    if (v < 0 || v > 1) return;
    InterlockedExchange(&g_mpOn, v);
    MpSetLink();
    g_mpUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Input", "MapShortcut", kMpName[v], g_iniPath)) {
        g_mpUnsaved = 1;
        Log("map prompts: MapShortcut %d (was %d; %s) applies now but could not be saved in SH4Refined.ini (error %lu)", v, was, from,
            GetLastError());
    } else {
        Log("map prompts: MapShortcut %d (was %d; %s)", v, was, from);
    }
}
static int __cdecl MpIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!g_mpReady) {
        ((Fn1)0x56CC40)(0x9C44);  // the buzzer: nothing to change
        return 0;
    }
    GpLock();
    v = StepValue(g_mpOn != 0, 2);
    if (v >= 0) MpSetLocked(v, "Options");
    GpUnlock();
    return 0;
}
static int __cdecl MpGet(void) { return g_mpReady && g_mpOn ? 1 : 0; }
static int __cdecl MpDesc(void) { return MP_ID0 + (!g_mpReady ? MPM_NA : g_mpOn ? MPM_D1 : MPM_D0); }
static void MpSnapshot(void) { g_mpSnap = g_mpOn; }                           // OmSnapshot (Options opens)
static int MpChanged(void) { return g_snapOn && g_mpOn != g_mpSnap; }         // OmChanged (PadChanged)
static void MpDiscard(void)                                                   // OmDiscard (No at the exit; under GpLock)
{
    if (g_mpOn != g_mpSnap) MpSetLocked((int)g_mpSnap, "Options: No at the exit");
}
static void MpIniReread(void)  // OmIniReread (under GpLock)
{
    char buf[32];
    int v;
    if (g_iniFallback || g_mpUnsaved) return;  // the menu's value stands until it is saved or set again
    GetPrivateProfileStringA("Input", "MapShortcut", kMpName[g_mpOn != 0], buf, sizeof buf, g_iniPath);
    v = MpReadKey(buf);
    if (v == (g_mpOn != 0)) return;
    Log("map prompts: [Input] MapShortcut read again: %d (was %d)", v, g_mpOn != 0);
    InterlockedExchange(&g_mpOn, v);
    MpSetLink();
    g_mpSnap = v;  // an outside edit is the new snapshot: "No" at the exit never undoes it
}
static void MpInstall(void)  // Init, after BgInstall
{
    static const Site kZoom = { 0x51D2EB, { 0x68, 0x83, 0x00, 0x00, 0x00, 0x6A, 0x00, 0xE8, 0x89, 0xE2, 0xFE, 0xFF }, 12 };  // push 83; push 0; call 50B580
    static const Site kScrap = { 0x51E331, { 0x6A, 0x02, 0xE8, 0x88, 0x9F, 0xFD, 0xFF, 0x50, 0xE8, 0xA2, 0x4D, 0x00, 0x00,
                                             0xA0, 0x84, 0x07, 0x09, 0x01, 0x83, 0xC4, 0x14 }, 21 };  // push 2; call 4F82C0; push eax; call 5230E0; ..; add esp, 14
    static const Site kLink = { 0x51BB2C, { 0xE8, 0x6F, 0x2C, 0x00, 0x00, 0x85, 0xC0, 0x74, 0x1A, 0x6A, 0x02, 0x6A, 0x00, 0xE8,
                                            0x62, 0xC9, 0xFD, 0xFF }, 18 };  // call 51E7A0; test; je; push 2; push 0; call 4F84A0
    static const Site kToMap = { 0x520C92, { 0xE8, 0x39, 0x94, 0x03, 0x00, 0x6A, 0x02, 0xE8, 0x22, 0x76, 0xFD, 0xFF, 0x50, 0xE8,
                                             0x3C, 0x24, 0x00, 0x00, 0x83, 0xC4, 0x08 }, 21 };  // call 55A0D0; push 2; call 4F82C0; push eax; call 5230E0; add esp, 8
    static const Site kFlag = { 0x51E7A0, { 0xA1, 0x88, 0x08, 0x09, 0x01, 0xC3 }, 6 };  // mov eax, [01090888]; ret (its only reader)
    static const Site kFade = { 0x51E770, { 0x51, 0x8B, 0x0D, 0x84, 0x08, 0x09, 0x01, 0xB8, 0x80, 0x00, 0x00, 0x00 }, 12 };  // MenuMapFadeGetRest
    static const BYTE kScrapId = 0x12;
    char buf[32];
    GpPatch set[4];
    MpTexts();
    IniStr("Input", "MapShortcut", buf, sizeof buf);
    g_mpOn = MpReadKey(buf);
    g_mpSnap = g_mpOn;
    if (!SiteOk(&kZoom) || !SiteOk(&kScrap) || !SiteOk(&kLink) || !SiteOk(&kToMap) || !SiteOk(&kFlag) || !SiteOk(&kFade) ||
        *(volatile const DWORD *)0x1090888) {
        Log("map prompts: %s is not the stock code (another mod?): the Map keeps its own prompts, no Scrap Book shortcut; the Map "
            "Shortcut row is unavailable", !SiteOk(&kZoom) ? "0051D2F2 (the zoom line)" : !SiteOk(&kScrap) ? "0051E339 (the Map's "
            "second line)" : !SiteOk(&kLink) ? "0051BB36 (the Map's link)" : !SiteOk(&kToMap) ? "00520C9F (the Scrap Book's line)" :
            !SiteOk(&kFlag) ? "0051E7A0 (the link flag's reader)" : !SiteOk(&kFade) ? "0051E770 (the Map's fade)" : "01090888 (the link flag, not 0)");
        return;
    }
    GpBranch(&set[0], 0x51D2F2, 0xE8, MpZoomDraw, 5);
    GpBranch(&set[1], 0x51E339, 0xE8, MpScrapDraw, 5);
    GpData(&set[2], 0x51BB36, &kScrapId, 1);
    GpBranch(&set[3], 0x520C9F, 0xE8, MpToMapDraw, 5);
    g_mpReady = GpApplyAll(set, 4, "map prompts");
    MpSetLink();
    Log("map prompts: %s (0051D2F2 / 0051E339 / 00520C9F the lines with the bound pad button's glyph, 0051BB36 the Map's link on the "
        "Scrap Book action, 01090888 the console's link flag); [Input] MapShortcut %d, PadGlyphs %d", g_mpReady ? "in" : "OFF",
        g_mpOn != 0, g_padGlyphs);
}
