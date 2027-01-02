// menupv_host.h: v3.88 P: the part of test\menu_host_test.c for the floating menu's samples (src\menupv_sim.h, menupv.inc, menupv_menu.inc).
// Part 1 stands before menu.inc: rows with the real rows' numbers, the values the samples read, and what a frame drew inside and outside the
// window. Part 2 (PVH_PART2) stands after it: the checks. With /DMENUPV_BASE it builds on the sources before v3.88 (to see it fail there).
#ifndef PVH_PART2
#define MO(g, i) ((g) << 8 | (i))              // (menurows.inc)
enum { MOG_SUB = 6, MOG_HB = 8, MOG_HUD = 9 /* v3.91 LOOK */, MO_BAROP = MO(10, 8), MO_BARPLACE = MO(10, 11) /* v3.91.1 */, MO_OTHER = 0x900 };
enum { SUB_SIZE, SUB_COLOUR, SUB_EDGE, SUB_BOX };  // (sh4windowmod.c)  // v3.91 ROWS: + Edge, Box
enum { MO_SUBS = MO(10, 60) };                 // v3.91 ROWS (menurows.inc: the Subtitles switch)
static BYTE g_pvCfg[0x24];                     // v3.91 ROWS (the game's options; byte 0x12 = subtitles)
#define CFG g_pvCfg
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
#include "../src/hudbelt_sim.h"                 // v3.91 LOOK: the belt cursor's stock colours and its vision colours
static unsigned HstOwnHex(int r) { return r == HUDR_WCUR ? 0x123456u : 0xAA33CCu; }
static unsigned HudCursorRgb(int item) { return HudCurRgb(HudRowGet(item ? HUDR_ICUR : HUDR_WCUR), HstOwnHex(item ? HUDR_ICUR : HUDR_WCUR)); }
#ifndef MENUPV_BASE
#include "../src/menupv.inc"
#endif
static float PvGet(int a) { (void)a; return 0; } static void PvSet(int a, float v, int s) { (void)a, (void)v, (void)s; }
enum { PR_BAROP, PR_OTHER, PR_CURSE, PR_BARS, PR_PLACE, PR_N };
// v3.91 LOOK: the HUD's rows, by their HUDR_* number, as menurows.inc makes them
static float MrGet(int a) { return (float)HudRowGet(a & 0xFF); }
static const char *PvWhy(int a) { return HudSetWhy(a & 0xFF, HudRowGet(HUDR_STYLE), HudRowGet(HUDR_BELT), HudRowGet(HUDR_BAR)) ? "grey" : NULL; }
enum { PVH_HEALTH, PVH_LINE, PVH_RING, PVH_CHARGE, PVH_REGEN, PVH_BELT, PVH_WCUR, PVH_ICUR };
static const MfRow *PvHud(int i)
{
    static const int kRow[8] = { HUDR_COLOUR, HUDR_LINE, HUDR_RING, HUDR_CHARGE, HUDR_REGEN, HUDR_BELT, HUDR_WCUR, HUDR_ICUR };
    static MfRow r[8];
    MfRow *const o = &r[i & 7];
    const int h = kRow[i & 7];
    o->label = "Row", o->help = "h", o->page = MFP_HUD, o->kind = MF_CHOICE, o->get = MrGet, o->set = PvSet, o->why = PvWhy, o->arg = MO(MOG_HUD, h);
    o->names = kHudSetWord[h], o->count = kHudSetCount[h], o->hi = (float)(o->count - 1), o->step = o->big = 1, o->def = -1;
    return o;
}
static unsigned g_pvFind; static int g_pvFound;       // how many corners of the last frame have this very colour
static const MfRow *PvRow(int i)
{
    static const MfRow k[PR_N] = { { "Bar Opacity", "h", 0, MF_DIAL, 0, 0, 0, 100, 10, 50, 100, "%", PvGet, PvSet, NULL, MO_BAROP }, { "Other", "h", 0, MF_BAR, 0, 0, 0, 100, 1, 10, 0, NULL, PvGet, PvSet, NULL, MO_OTHER },
        { "Curse Meter", "h", 0, MF_BAR, 0, 0, 0, 2, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_HB, HB_K_CURSE) }, { "Health Bars", "h", 0, MF_BAR, 0, 0, 0, 2, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_HB, HB_K_BARS) },
        { "Bar Place", "h", 0, MF_BAR, 0, 0, 0, 1, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO_BARPLACE } };
    static const MfRow sub[4] = { { "Dial", "h", 0, MF_DIAL, 0, 0, 0, 100, 10, 50, 100, "%", PvGet, PvSet, NULL, 1 }, { "Subtitle Edge", "h", 0, MF_BAR, 0, 0, 0, 3, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_SUB, 2) },
        { "Subtitle Size", "h", 0, MF_BAR, 0, 0, 0, 3, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_SUB, SUB_SIZE) }, { "Subtitle Colour", "h", 0, MF_BAR, 0, 0, 0, 8, 1, 1, 0, NULL, PvGet, PvSet, NULL, MO(MOG_SUB, SUB_COLOUR) } };
    return g_pvRows == 3 ? PvHud(i) : g_pvRows == 2 ? &sub[i & 3] : &k[i % PR_N];
}
// what the last frame drew: in the window's sample box, beside the window; user pictures; anything off the screen
static float g_pvWin[4], g_pvBox[4], g_pvWant[4]; static int g_pvIn, g_pvOut, g_pvUser, g_pvOff, g_pvRight /* corners in the box's right fifth */; static double g_pvAlpha;
static void PvSee(const HstBatch *b)
{
    int i, s;
    g_pvIn = g_pvOut = g_pvUser = g_pvOff = g_pvRight = 0, g_pvAlpha = 0;
    for (g_pvFound = i = 0; i < b->n; ++i) g_pvFound += b->v[i].c == g_pvFind;
    for (s = 0; s < b->nseg; ++s) g_pvUser += b->seg[s].tex == HST_USER;
    for (i = 0; i < b->n; ++i) {
        const float x = b->v[i].x, y = b->v[i].y, q = (b->v[i].c & 0xFFFFFF ? 20.0f : 30.0f) * g_h / 720;  // v3.90 HUD: a window's shadow falls 1.35 x 22 = 29.7 units down; Flat's square corner shows it at the screen's edge
        if (!b->v[i].c) continue;              // (the outer, empty edge of a shadow)
        if (g_pvWant[3] > 0 && !(x >= g_pvWin[0] - 20 * g_h / 720 && x <= g_pvWin[2] + 20 * g_h / 720) && (x < g_pvWant[0] - 20 * g_h / 720 || x > g_pvWant[2] + 20 * g_h / 720 || y < g_pvWant[1] - 20 * g_h / 720 || y > g_pvWant[3] + q)) ++g_pvOff;  // (out of its own box)
        if (x < -1 || y < -1 || x > g_w + 1 || y > g_h + 1) ++g_pvOff;
        if (g_pvBox[3] > 0 && x >= g_pvBox[0] && x <= g_pvBox[2] && y >= g_pvBox[1] && y <= g_pvBox[3]) ++g_pvIn, g_pvRight += x > g_pvBox[0] + 0.8f * (g_pvBox[2] - g_pvBox[0]), g_pvAlpha += b->v[i].c >> 24;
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
    // v3.91.1: Bar Place shows the same three figures: the bars over them, or listed in the corner (the user: "have it show us a preview of Bar Place")
    a = PvN(PR_PLACE); T(a == c && a != plus); g_pvX[HBX_PLACE] = HBP_HUD, b = PvN(PR_PLACE), k = PvN(PR_BARS); T(b > 0 && b == k && b != plus); PvAim(PR_PLACE), a = g_pvRight; g_pvX[HBX_PLACE] = 0, PvAim(PR_PLACE); T(a > g_pvRight + 20);
    // ---- Style Stock: the game's own picture for the other rows, v3.90 HUD (the user, 2026-12-25): with Playable Eileen On too; no picture: words
    g_hudV[HUDR_STYLE] = HSS_STOCK;
    g_hudV[HUDR_BAR] = 0, k = PvN(PR_OTHER); T(!g_pvUser && k > 0);  // v4.7.0 HDBAR: the bar in HD is drawn, no picture asked for
    g_hudV[HUDR_BAR] = 1;      // Original: the game's picture
    memset(g_pvBank, 0, sizeof g_pvBank), *(short *)g_pvBank = 1, g_pvBank[4] = 0x40, g_pvBank[5] = 0x60, ((WORD *)g_pvBank)[0x20] = 256, ((WORD *)g_pvBank)[0x22] = 256, g_pvBank[(0x60 + 0x0C) / 4] = 0x20, g_pvBank[(0x80 + 0x1C) / 4] = 0x1234;
    a = PvN(PR_OTHER); T(g_pvUser >= 1 && a > 0); b = PvN(PR_CURSE); T(!g_pvUser && b > 0);
    for (i = HUDP_NONE; i <= HUDP_NEW; ++i) { g_pvPe = i, k = PvN(PR_OTHER); T(g_pvUser >= 1 && k == a); } g_pvPe = HUDP_NONE;
    g_pvBank[(0x80 + 0x1C) / 4] = 0; c = PvN(PR_OTHER); T(!g_pvUser && c > 0 && !g_mhOff); g_pvBank[0] = 0; c = PvN(PR_OTHER); T(!g_pvUser && c > 0);  // (not made; not in memory)
    g_hudV[HUDR_STYLE] = 1, g_hudV[HUDR_BAR] = 0;
    // ---- gone at once: another row, another page, H, the menu closed
    g_hb[HB_K_CURSE] = HB_CMV_ON; a = PvN(PR_CURSE); T(PvN(PR_OTHER) == plus && a != plus);
    k = g_draws; g_mhUi.hide = 1, PvAim(PR_CURSE); T(g_draws == k && !g_pvIn && !g_pvOut); g_mhUi.hide = 0;
    Pad(1, 1), Tick(1), Pad(1, 0), Tick(4); T(!MfOpen()); k = g_draws; MfDraw(); T(g_draws == k);
    // ---- every picture and size: the box is in the window or beside it, whole, on the screen, over nothing of the window; nothing is lost
    for (i = 0; i < 8; ++i) for (z = 0; z < 3; ++z) for (k = 0; k < PR_N; ++k) {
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
        g_mhSize = 100; PvOpen(MFP_SOUND, 2); g_mhUi.focus = k; MhGeo(&g);
        T(MhPvSubAt(&x, &room) == (k >= 1)); if (k < 1) continue;  /* v3.91 ROWS: Subtitle Edge shows the sample too */
        px = 0.5f * g_w + (x - 256.0f) * sx; T(room > 0 && px - 0.5f * room * sx >= 0 && px + 0.5f * room * sx <= g_w && (px + 0.5f * room * sx <= g.win.x || px - 0.5f * room * sx >= g.win.x + g.win.w));
        g_mhUi.hide = 1; T(!MhPvSubAt(&x, &room)); g_mhUi.hide = 0; T(MhPvSubAt(&x, &room)); g_mhUi.page = MFP_HUD; T(!MhPvSubAt(&x, &room)); g_mhUi.page = MFP_SOUND;
        Pad(1, 1), Tick(1), Pad(1, 0), Tick(4); T(!MfOpen() && !MhPvSubAt(&x, &room));
    }
#endif
    // ---- v3.91 LOOK: the chosen row starts the sample; the belt's cursor; the colour words
    {
        static const int kColRow[5] = { PVH_HEALTH, PVH_LINE, PVH_RING, PVH_WCUR, PVH_ICUR };
        HstPick p = { HSS_FLAT, 0, 0, 0, 1.0f, 0.7f }; HstLook l; int hudKeep[HUDR_N], q;
        memcpy(hudKeep, g_hudV, sizeof hudKeep);
        g_w = 1280, g_h = 720, g_mhSize = 100; PvOpen(MFP_HUD, 3); T(g_mhPage.n >= 8);
#define LKSTEP(ms) do { for (q = 0; q < (ms); q += 16) g_now += 16, MfDraw(); } while (0)
        for (i = 0; i < 10; ++i) {             // whenever in the ten seconds the row is chosen
            g_mhUi.focus = PVH_BELT; LKSTEP(300 + 1000 * i);
            g_mhUi.focus = PVH_CHARGE; LKSTEP(350); T(g_mhHpl.charge > 0.1f); LKSTEP(1500); T(g_mhHpl.charge > 0.95f);
            g_mhUi.focus = PVH_REGEN; LKSTEP(600); T(g_mhHpl.regenAny > 0.2f && g_mhHpl.level > 0.45f && g_mhHpl.level < 0.75f);
            g_mhUi.focus = PVH_RING; LKSTEP(350); T(g_mhHpl.charge > 0.1f);
            g_mhUi.focus = PVH_HEALTH; LKSTEP(350); T(g_mhHpl.level > 0.8f && g_mhHpl.charge < 0.01f);
        }
        g_mhUi.focus = PVH_CHARGE; LKSTEP(3200); T(g_mhHpl.charge < 0.5f); LKSTEP(8500); T(g_mhHpl.charge > 0.5f);  // the loop goes on by itself
        LKSTEP(2500); g_hudV[HUDR_CHARGE] = 1; LKSTEP(350); T(g_mhHpl.charge > 0.1f); g_hudV[HUDR_CHARGE] = 0;      // another value: again from the charge
        // the belt: its three rows show it, each cursor in its own colour, Stock in the game's two
        for (k = PVH_BELT; k <= PVH_ICUR; ++k) { PvAim(k); T(MhPvKind() == MPV_BELT && g_pvIn + g_pvOut > 60 && !g_pvOff); }
        for (z = 0; z < 2; ++z) for (i = 0; i < 9; ++i) {
            const int r = z ? HUDR_ICUR : HUDR_WCUR; const float a = 0.86f;
            g_hudV[HUDR_BELT] = 1, g_hudV[r] = i, g_vis = HBT_STOCK, HstLookMake(&l, &p, HBT_STOCK, 1.0f), l.style = HSS_GLASS;
            g_pvFind = HstC(&l, i < 8 ? kHudSetRgb[i] : HstOwnHex(r), a); PvAim(z ? PVH_ICUR : PVH_WCUR); T(g_pvFound > 8);
        }
        g_hudV[HUDR_BELT] = 0; g_pvFind = HstC(&l, HbltRgbOfPs2(HBLT_STOCK_WEAPON), 0.86f); PvAim(PVH_BELT); T(g_pvFound > 8); g_hudV[HUDR_BELT] = 1;
        // the words: each in its colour, readable on the window and on the chosen row, whatever the HUD's colour; grey when the row is; plain in a vision
        for (c = 0; c < HSC_N; ++c) {
            g_hudV[HUDR_COLOUR] = c, p.colMain = c, HstLookMake(&l, &p, HBT_STOCK, 1.0f);
            for (i = 0; i < 8; ++i) { const unsigned w = MfWordRgb(&l, kHudSetRgb[i]); T(HstContrast(w, l.panel0) >= 4.5f && HstContrast(w, l.panel1) >= 4.5f && HstContrast(w, HstMix(l.panel0, l.accent, 0.24f * HstClampF(0.34f / (HstLight(l.accent) + 0.02f), 0.40f, 1.0f))) >= 4.4f); }
            for (k = 0; k < 5; ++k) for (i = 0; i < 8; ++i) {
                const int h = PvHud(kColRow[k])->arg & 0xFF; if (i >= kHudSetCount[h]) continue;
                memcpy(g_hudV, hudKeep, sizeof hudKeep), g_hudV[HUDR_COLOUR] = c, g_hudV[h] = i, p.colMain = g_hudV[HUDR_COLOUR], HstLookMake(&l, &p, HBT_STOCK, 1.0f);
                g_pvFind = HstC(&l, MfWordRgb(&l, kHudSetRgb[i]), 1.0f); PvAim(PVH_REGEN); T(g_pvFound > 0);
            }
        }
        memcpy(g_hudV, hudKeep, sizeof hudKeep), g_hudV[HUDR_BELT] = 0, g_hudV[HUDR_WCUR] = 4, p.colMain = 0, HstLookMake(&l, &p, HBT_STOCK, 1.0f), g_pvFind = HstC(&l, MfWordRgb(&l, kHudSetRgb[4]), 1.0f); PvAim(PVH_REGEN); T(!g_pvFound);
        g_hudV[HUDR_BELT] = 1; PvAim(PVH_REGEN); T(g_pvFound > 0);
        for (i = 1; i < HBT_N; ++i) {          // a vision: its own palette only: the same picture for every colour of the player's
            int m[2]; g_vis = i, g_now += 16;   // (a new opening: the frame pulses from its start)
            for (z = 0; z < 2; ++z) { g_hudV[HUDR_WCUR] = z ? 3 : 4, g_hudV[HUDR_COLOUR] = z ? 3 : 4, HstLookMake(&l, &p, i, 1.0f), g_pvFind = HstC(&l, kHudSetRgb[z ? 3 : 4], 1.0f); PvAim(PVH_WCUR); T(!g_pvFound); m[z] = g_pvIn + g_pvOut; g_pvFind = HstC(&l, HbltSelRgb(&l, HBLS_WEAPON), 0.86f), PvAim(PVH_WCUR); T(g_pvFound > 8); }
            T(m[0] == m[1]);
        }
        g_vis = HBT_STOCK, memcpy(g_hudV, hudKeep, sizeof hudKeep), g_pvFind = 0;
        for (i = 0; i < 8; ++i) for (z = 0; z < 3; ++z) for (k = PVH_BELT; k <= PVH_ICUR; ++k) { g_w = kS[i].w, g_h = kS[i].h, g_mhSize = kZ[z], g_lostN = 0; PvOpen(MFP_HUD, 3); PvAim(k); T(g_pvIn + g_pvOut > 60 && !g_pvOff && !g_lostN); }
    }
    // ---- nothing of the game or of the settings was written
    g_hb[HB_K_BARS] = hb[0], g_hb[HB_K_CURSE] = hb[1]; T(!memcmp(hud, (void *)0x108DAC0, 64) && !memcmp(gauge, (void *)0x10A0F20, 64) && g_draws > drawn && !g_anom);
    g_w = 1280, g_h = 720, g_mhSize = size, g_pvRows = 0, g_hudV[HUDR_STYLE] = 1; Fresh();
}
#endif
