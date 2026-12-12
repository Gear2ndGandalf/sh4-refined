// ================================================================ v3.69.0 P1 I3: Options > Display > Wide Screen > Movies
// Original (v3.68's look: the 4:3 frame in the middle) / Zoom (default: the movie files' baked letterbox leaves the screen, centred on each movie's active rows)
// / Full Width (the whole width, top and bottom cut). The ini words are Original / Zoom / FullWidth (the older Pillarbox / Fill read too). Rules: movie_sim.h (test\movie_sim_test.c). Research: staging\v369_qa\research\R2.md.
// One site, 0x412E0F in MovieDrawFrame 0x412CA0: `call 563D20` (GfxQueueRect, cdecl, 10 args) of the full-frame quad
// (stock bytes E8 0C 0F 15 00, byte-checked, listed in SH4WM_Patches by Poke). The hook queues the same quad scaled around
// the canvas centre when Menus43's interface set is in use (the flush at 0x412E5D lands in space 1, the centred 4:3 canvas;
// the quad spreads over the sides, the viewport clips it); otherwise it passes the call through unchanged. The fade, the
// subtitles and Present / Clear are the movie loop's own and are not touched. The title movie (id [0xECB1A8] = 0) stays 4:3.
// Texts: MSG_V66 + 112 .. 115 (the plan's P1 block): three value words and one description line that MvDesc rewrites.
#include "movie_sim.h"  // the pure rules (test\movie_sim_test.c)
#define MV_SITE 0x412E0Fu
#define MV_ID0 (MSG_V66 + 112)
enum { MVM_V0, MVM_V1, MVM_V2, MVM_D, MVM_N };
typedef char MvTextsFit[MVM_N <= 4 && MSG_V66 + 128 <= MSG_END ? 1 : -1];
static BYTE g_txtMv[MVM_N][64];
static DWORD g_mvIds[MV_N];
static int g_mvMode = MV_DEFAULT, g_mvOk, g_mvUnsaved, g_mvSnap = MV_DEFAULT;  // v3.69 fix 1 (P1-MOV-001): g_mvSnap = the value when Options opened
static volatile LONG g_mvQRow, g_mvQMovie;

static const BYTE *MvText(int id)  // MsgText: MSG_V66 + 112 .. 127 (115 and up: P4 / P5 until the merge)
{
    const int i = id - MV_ID0;
    return g_txtMv[i >= 0 && i < MVM_N ? i : MVM_D];
}
static void MvTexts(void)
{
    int v;
    Encode(g_txtMv[MVM_V0], sizeof g_txtMv[0], OLW_WIDESCREEN_MOVIES_V_ORIGINAL);
    Encode(g_txtMv[MVM_V1], sizeof g_txtMv[0], OLW_WIDESCREEN_MOVIES_V_ZOOM);
    Encode(g_txtMv[MVM_V2], sizeof g_txtMv[0], OLW_WIDESCREEN_MOVIES_V_FULL_WIDTH);
    for (v = 0; v < MV_N; ++v) g_mvIds[v] = MV_ID0 + MVM_V0 + v;
    Encode(g_txtMv[MVM_D], sizeof g_txtMv[0], OLW_WIDESCREEN_MOVIES_VD_ZOOM);
}
static void MvReadIni(void)
{
    char buf[48];
    int known;
    GetPrivateProfileStringA("Window", "Movies", "", buf, sizeof buf, g_iniPath);
    g_mvMode = MvParse(buf, &known);
    g_mvSnap = g_mvMode;
    if (!known) Log("movies: [Window] Movies=%s is not Original, Zoom or FullWidth (nor the older Pillarbox / Fill): FullWidth", buf);  // v3.70.1 P3: the default
}
static void MvSet(int mode, const char *from)
{
    const int was = g_mvMode;
    g_mvMode = mode;
    g_mvUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "Movies", MvIni(mode), g_iniPath)) {
        g_mvUnsaved = 1;
        Log("movies: Movies %s (was %s; %s) applies at the next movie but could not be saved in SH4Refined.ini (error %lu)",
            MvIni(mode), MvIni(was), from, GetLastError());
    } else if (LogQuota(&g_mvQRow, 100)) {
        Log("movies: Movies %s (was %s; %s)%s", MvIni(mode), MvIni(was), from, g_mvOk ? "" : " (its hook is not in: no effect)");
    }
}
static int __cdecl MvRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!g_mvOk || WsNarrowNow()) {  // v3.70.1 P3: + grey at 4:3 (widescreen.inc)
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: nothing to change
    }
    v = StepValue(g_mvMode, MV_N);
    if (v >= 0) MvSet(v, "Options");
    return 0;
}
static int __cdecl MvRowGet(void) { return g_mvMode; }
// v3.69 fix 1 (P1-MOV-001): the Options snapshot / changed / discard paths, as Cut-scene View's (widescreen.inc WsSnapshot / WsChanged /
// WsDiscard): MvSet writes the ini at once, so "No" puts back both the mode and the ini word (MvSet of the snapshot)
static void MvSnapshot(void) { g_mvSnap = g_mvMode; }                          // ResetPages
static int MvChanged(void) { return MvDirty(g_snapOn, g_mvMode, g_mvSnap); }  // PadChanged
static void MvDiscard(void)                                                    // DiscardOwn ("No")
{
    if (g_mvMode != g_mvSnap) MvSet(g_mvSnap, "Options: No at the exit");
}
static int __cdecl MvRowDesc(void)  // one id, its text rewritten per value (the Options draws one description at a time)
{
    Encode(g_txtMv[MVM_D], sizeof g_txtMv[0], !g_mvOk ? OLW_NA_GAME : WsNarrowNow() ? OLW_WIDESCREEN_GREY_43 : g_mvMode == MV_PILLAR ? OLW_WIDESCREEN_MOVIES_VD_ORIGINAL :
           g_mvMode == MV_FILL ? OLW_WIDESCREEN_MOVIES_VD_FULL_WIDTH : OLW_WIDESCREEN_MOVIES_VD_ZOOM);
    return MV_ID0 + MVM_D;
}

// the hook: GfxQueueRect(x0, y0, x1, y1, u0, v0, u1, v1, c0, c1) (cdecl; the floats are passed as the stock call pushes them)
typedef void(__cdecl *MvQueueFn)(float, float, float, float, float, float, float, float, DWORD, DWORD);
static void __cdecl MovieRect(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, DWORD c0, DWORD c1)
{
    const MvQueueFn queue = (MvQueueFn)0x563D20;
    const int id = *(volatile int *)0xECB1A8;
    float s = 1.0f;
    if (g_haveConsts && g_scale2d > 1.001f && MvStockQuad(x0, y0, x1, y1, u0, v0, u1, v1))
        s = MvScale(g_mvMode, WsShape(*(volatile int *)0x5D524C, *(volatile int *)0x5D5250), id);
    if (s > 1.0f) {
        int a, b;
        MvRect(s, MvCentre(g_mvMode, id), &x0, &y0, &x1, &y1);  // fix 2: centred on the movie's active rows
        MvRows(s, y0, &a, &b);
        if (LogQuota(&g_mvQMovie, 60))
            Log("movies: movie %d: %s at %dx%d, scale %.3f, rows %d..%d of 480 shown", id, MvIni(g_mvMode),
                *(volatile int *)0x5D524C, *(volatile int *)0x5D5250, s, a, b);
    }
    queue(x0, y0, x1, y1, u0, v0, u1, v1, c0, c1);
}
static void MvInstall(void)  // Init, after Menus43 and the widescreen hooks
{
    static const Site kSite = { MV_SITE, { 0xE8, 0x0C, 0x0F, 0x15, 0x00 }, 5 };  // call 563D20 (GfxQueueRect)
    MvReadIni();
    MvTexts();
    if (!SiteOk(&kSite)) {
        const BYTE *p = (const BYTE *)(ULONG_PTR)MV_SITE;
        Log("movies: unexpected bytes at %08lX (%02X %02X %02X %02X ...): Movies stays Original; the row buzzes", MV_SITE, p[0], p[1], p[2], p[3]);
        return;
    }
    g_mvOk = PokeBranch(MV_SITE, 0xE8, MovieRect, 5);
    if (!g_mvOk) {
        Log("movies: %08lX could not be written (error %lu): Movies stays Original", MV_SITE, GetLastError());
        return;
    }
    if (*(const BYTE *)(ULONG_PTR)MV_SITE != 0xE8 || *(const DWORD *)(ULONG_PTR)(MV_SITE + 1) + MV_SITE + 5 != (DWORD)(ULONG_PTR)MovieRect) {
        BYTE back[5] = { 0xE8, 0x0C, 0x0F, 0x15, 0x00 };
        Poke(MV_SITE, back, 5);  // read back wrong: the game's call again
        g_mvOk = 0;
        Log("movies: %08lX did not read back: put back", MV_SITE);
        return;
    }
    Log("movies: Movies %s ([Window] Movies=%s): the movie quad is scaled around the centre in a wide shape (%08lX hooked; the "
        "title movie stays 4:3)", MvIni(g_mvMode), MvIni(g_mvMode), MV_SITE);
}
