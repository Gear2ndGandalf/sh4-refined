// menupv_host.h: v3.88 P: the part of test\menu_host_test.c for the floating menu's samples (src\menupv_sim.h, menupv.inc, menupv_menu.inc).
// Part 1 stands before menu.inc: rows with the real rows' numbers, the values the samples read, and what a frame drew inside and outside the
// window. Part 2 (PVH_PART2) stands after it: the checks. With /DMENUPV_BASE it builds on the sources before v3.88 (to see it fail there).
#ifndef PVH_PART2
#define MO(g, i) ((g) << 8 | (i))              // (menurows.inc)
enum { MOG_SUB = 6, MOG_HB = 8, MO_BAROP = MO(10, 8), MO_OTHER = 0x900 };
enum { SUB_SIZE, SUB_COLOUR };                 // (sh4windowmod.c)
#include "../src/hudbars_sim.h"
#include "../src/hbhud_sim.h"
#include "../src/hud_sim.h"
enum { HB_K_BARS, HB_K_CURSE, HB_K_N };        // (hudbars.inc)
enum { HBX_OPAC, HBX_PLACE, HBX_N };
static volatile LONG g_hb[HB_K_N] = { 2, 1 };
static int g_pvX[HBX_N], g_pvPe, g_pvOurs, g_pvBank[64];
static int HbxGet(int r) { return g_pvX[r]; }
static const volatile void *g_hbPe; static float g_hbPeTh[3] = { 0.35f, 0.50f, 1.0f };
static void HbPeFind(void) { g_hbPe = g_pvOurs ? g_pvX : NULL; } static void HbPeIni(void) {}
static int HudPe(void) { return g_pvPe; } static int HudOwns(int bit) { (void)bit; return g_pvOurs; }
static float HwS(void) { const float s = g_w / g_h * 0.75f; return s > 1.001f ? s : 1.0f; }
static BYTE *__cdecl G_PvBank(DWORD id) { return id == 0xF004F1DF && g_pvBank[0] ? (BYTE *)g_pvBank : NULL; }
#ifndef MENUPV_BASE
#include "../src/menupv.inc"
#endif
static float PvGet(int a) { (void)a; return 0; } static void PvSet(int a, float v, int s) { (void)a, (void)v, (void)s; }
enum { PR_BAROP, PR_OTHER, PR_CURSE, PR_BARS };
static const MfRow *PvRow(int i)
{
    static const MfRow k[4] = { { "Bar Opacity", "h", 0, MF_DIAL, 0, 0, 0, 100, 10, 50, 100, "%", PvGet, PvSet, NULL, MO_BAROP }, { "Other", "h", 0, MF_BAR, 0, 0, 0, 100, 1, 10, 0, NULL, PvGet, PvSet, NULL, MO_OTHER },
        { "Curse Meter", "h", 0, MF_BAR, 0, 0, 0, 2, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_HB, HB_K_CURSE) }, { "Health Bars", "h", 0, MF_BAR, 0, 0, 0, 2, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_HB, HB_K_BARS) } };
    static const MfRow sub[4] = { { "Dial", "h", 0, MF_DIAL, 0, 0, 0, 100, 10, 50, 100, "%", PvGet, PvSet, NULL, 1 }, { "Subtitle Edge", "h", 0, MF_BAR, 0, 0, 0, 3, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_SUB, 2) },
        { "Subtitle Size", "h", 0, MF_BAR, 0, 0, 0, 3, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_SUB, SUB_SIZE) }, { "Subtitle Colour", "h", 0, MF_BAR, 0, 0, 0, 8, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_SUB, SUB_COLOUR) } };
    return g_pvRows == 2 ? &sub[i & 3] : &k[i & 3];
}
// what the last frame drew: in the window's sample box, beside the window; user pictures; anything off the screen
static float g_pvWin[4], g_pvBox[4], g_pvWant[4]; static int g_pvIn, g_pvOut, g_pvUser, g_pvOff; static double g_pvAlpha;
static void PvSee(const HstBatch *b)
{
    int i, s;
    g_pvIn = g_pvOut = g_pvUser = g_pvOff = 0, g_pvAlpha = 0;
    for (s = 0; s < b->nseg; ++s) g_pvUser += b->seg[s].tex == HST_USER;
    for (i = 0; i < b->n; ++i) {
        const float x = b->v[i].x, y = b->v[i].y, q = (b->v[i].c & 0xFFFFFF ? 20.0f : 30.0f) * g_h / 720;  // v3.90 HUD: a window's shadow falls 1.35 x 22 = 29.7 units down; Flat's square corner shows it at the screen's edge
        if (!b->v[i].c) continue;              // (the outer, empty edge of a shadow)
        if (g_pvWant[3] > 0 && !(x >= g_pvWin[0] - 20 * g_h / 720 && x <= g_pvWin[2] + 20 * g_h / 720) && (x < g_pvWant[0] - 20 * g_h / 720 || x > g_pvWant[2] + 20 * g_h / 720 || y < g_pvWant[1] - 20 * g_h / 720 || y > g_pvWant[3] + q)) ++g_pvOff;  // (out of its own box)
        if (x < -1 || y < -1 || x > g_w + 1 || y > g_h + 1) ++g_pvOff;
        if (g_pvBox[3] > 0 && x >= g_pvBox[0] && x <= g_pvBox[2] && y >= g_pvBox[1] && y <= g_pvBox[3]) ++g_pvIn, g_pvAlpha += b->v[i].c >> 24;
        else if (x < g_pvWin[0] - 20 * g_h / 720 || x > g_pvWin[2] + 20 * g_h / 720) ++g_pvOut, g_pvAlpha += b->v[i].c >> 24;  // (the window's shadow stays nearer)
    }
}
#else
static void PvAim(int f)                       // the row f chosen, the loop at its start; one frame
{
    MfGeo g;
    MhGeo(&g);
    g_pvWin[0] = g.win.x, g_pvWin[1] = g.win.y, g_pvWin[2] = g.win.x + g.win.w, g_pvWin[3] = g.win.y + g.win.h;
    g_pvBox[0] = g.sample.x, g_pvBox[1] = g.sample.y, g_pvBox[2] = g.sample.x + g.sample.w, g_pvBox[3] = g.sample.h > 0 ? g.sample.y + g.sample.h : 0;
    g_pvWant[3] = 0;
#ifndef MENUPV_BASE
    if (!(g.sample.h > 0)) { const float w[4] = { g.win.x, g.win.y, g.win.w, g.win.h }; if (!PvwBeside(g_w, g_h, w, g.u, MF_EDGE * g_h / 720, g_pvWant)) g_pvWant[3] = 0; }
#endif
    g_mhUi.focus = f, g_mhOpenT = g_now, g_mhHplT = 0, g_pvIn = g_pvOut = g_pvUser = 0;
    MfDraw();
}
static int PvN(int f) { PvAim(f); return g_pvIn + g_pvOut; }
static void F8(int ticks); static void Tick(int k); static void Fresh(void); static void Pad(int b, int d);
static void PvOpen(int page, int rows) { Fresh(), g_pvRows = rows, g_mhUi.page = page, F8(2), Tick(4); T(MfOpen() && g_mhUi.page == page); }
static void PvHost(void)
{
    static const struct { float w, h; } kS[8] = { { 640, 480 }, { 960, 720 }, { 1280, 720 }, { 1920, 1080 }, { 1720, 720 }, { 3440, 1440 }, { 2560, 720 }, { 5120, 1440 } };
    static const int kZ[3] = { 100, 125, 150 };
    const int size = g_mhSize, drawn = g_draws; int i, k, z, plus, a, b, c, beside = 0; double al;
    LONG hb[HB_K_N]; BYTE hud[64], gauge[64];
    // ---- each row with a sample of its own shows it, by its value; the others show the health plus
    g_hudV[HUDR_STYLE] = 1; PvOpen(MFP_HUD, 1);
    for (i = 0; i < HB_K_N; ++i) hb[i] = g_hb[i];
    memcpy(hud, (void *)0x108DAC0, 64), memcpy(gauge, (void *)0x10A0F20, 64);
    g_hb[HB_K_BARS] = 2, g_hb[HB_K_CURSE] = HB_CMV_ON; plus = PvN(PR_OTHER); T(plus > 100);
    g_hb[HB_K_CURSE] = HB_CMV_OFF, a = PvN(PR_CURSE), g_hb[HB_K_CURSE] = HB_CMV_ON, b = PvN(PR_CURSE), g_hb[HB_K_CURSE] = HB_CMV_WITH, c = PvN(PR_CURSE); T(a != b && b != c && a != c && a != plus && b != plus);
    g_hb[HB_K_BARS] = 0, a = PvN(PR_BARS), g_hb[HB_K_BARS] = 1, b = PvN(PR_BARS), g_hb[HB_K_BARS] = 2, c = PvN(PR_BARS); T(a > 0 && a < b && b < c && a != plus);
    k = PvN(PR_BAROP); T(k == c); al = g_pvAlpha, g_pvX[HBX_OPAC] = 9, PvAim(PR_BAROP); T(g_pvAlpha < al * 0.98); g_pvX[HBX_OPAC] = 0;
    // ---- Style Stock: the game's own picture for the other rows, v3.90 HUD (the user, 2026-12-25): with Playable Eileen On too; no picture: words
    g_hudV[HUDR_STYLE] = HSS_STOCK;
    memset(g_pvBank, 0, sizeof g_pvBank), *(short *)g_pvBank = 1, g_pvBank[4] = 0x40, g_pvBank[5] = 0x60, ((WORD *)g_pvBank)[0x20] = 256, ((WORD *)g_pvBank)[0x22] = 256, g_pvBank[(0x60 + 0x0C) / 4] = 0x20, g_pvBank[(0x80 + 0x1C) / 4] = 0x1234;
    a = PvN(PR_OTHER); T(g_pvUser >= 1 && a > 0); b = PvN(PR_CURSE); T(!g_pvUser && b > 0);
    for (i = HUDP_NONE; i <= HUDP_NEW; ++i) { g_pvPe = i, k = PvN(PR_OTHER); T(g_pvUser >= 1 && k == a); } g_pvPe = HUDP_NONE;
    g_pvBank[(0x80 + 0x1C) / 4] = 0; c = PvN(PR_OTHER); T(!g_pvUser && c > 0 && !g_mhOff); g_pvBank[0] = 0; c = PvN(PR_OTHER); T(!g_pvUser && c > 0);  // (not made; not in memory)
    g_hudV[HUDR_STYLE] = 1;
    // ---- gone at once: another row, another page, H, the menu closed
    g_hb[HB_K_CURSE] = HB_CMV_ON; a = PvN(PR_CURSE); T(PvN(PR_OTHER) == plus && a != plus);
    k = g_draws; g_mhUi.hide = 1, PvAim(PR_CURSE); T(g_draws == k && !g_pvIn && !g_pvOut); g_mhUi.hide = 0;
    Pad(1, 1), Tick(1), Pad(1, 0), Tick(4); T(!MfOpen()); k = g_draws; MfDraw(); T(g_draws == k);
    // ---- every picture and size: the box is in the window or beside it, whole, on the screen, over nothing of the window; nothing is lost
    for (i = 0; i < 8; ++i) for (z = 0; z < 3; ++z) for (k = 0; k < 4; ++k) {
        g_w = kS[i].w, g_h = kS[i].h, g_mhSize = kZ[z], g_lostN = 0; PvOpen(MFP_HUD, 1);
        PvAim(k); if (!(g_pvIn + g_pvOut > 20 && !g_pvOff && !g_lostN)) printf("  %gx%g at %d %%, row %d: in %d beside %d off %d lost %d\n", g_w, g_h, kZ[z], k, g_pvIn, g_pvOut, g_pvOff, g_lostN);
        T(g_pvIn + g_pvOut > 20); T(!g_pvOff && !g_lostN); T((g_pvBox[3] > 0) == (g_pvOut == 0)); beside += g_pvOut > 0;
        g_mhUi.page = MFP_ENEMIES, MfPageBuild(MFP_ENEMIES), PvAim(k); T(!g_pvIn && !g_pvOut);
    }
    T(beside >= 12);                           // (the smaller pictures and sizes have no room in the window)
    // ---- the subtitle line's place: only for its two rows, on its page, in an open and visible menu; in the wider free side
#ifndef MENUPV_BASE
    for (i = 0; i < 8; ++i) for (k = 0; k < 4; ++k) {
        float x = -1, room = -1, px; MfGeo g; const float sx = kS[i].w / (512.0f * (g_w = kS[i].w, g_h = kS[i].h, HwS()));
        g_mhSize = 100; PvOpen(MFP_SETTINGS, 2); g_mhUi.focus = k; MhGeo(&g);
        T(MhPvSubAt(&x, &room) == (k >= 2)); if (k < 2) continue;
        px = 0.5f * g_w + (x - 256.0f) * sx; T(room > 0 && px - 0.5f * room * sx >= 0 && px + 0.5f * room * sx <= g_w && (px + 0.5f * room * sx <= g.win.x || px - 0.5f * room * sx >= g.win.x + g.win.w));
        g_mhUi.hide = 1; T(!MhPvSubAt(&x, &room)); g_mhUi.hide = 0; T(MhPvSubAt(&x, &room)); g_mhUi.page = MFP_HUD; T(!MhPvSubAt(&x, &room)); g_mhUi.page = MFP_SETTINGS;
        Pad(1, 1), Tick(1), Pad(1, 0), Tick(4); T(!MfOpen() && !MhPvSubAt(&x, &room));
    }
#endif
    // ---- nothing of the game or of the settings was written
    g_hb[HB_K_BARS] = hb[0], g_hb[HB_K_CURSE] = hb[1]; T(!memcmp(hud, (void *)0x108DAC0, 64) && !memcmp(gauge, (void *)0x10A0F20, 64) && g_draws > drawn && !g_anom);
    g_w = 1280, g_h = 720, g_mhSize = size, g_pvRows = 0, g_hudV[HUDR_STYLE] = 1; Fresh();
}
#endif
