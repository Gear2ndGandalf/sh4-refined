// v3.86 U4: the HUD host. Part 1: hud_sim.h (table, gates, charge, fade, import, sample). Part 2: src\hud.inc itself, with the real
// hudset.inc, hudplus_sim.h and hudstyle_sim.h, over fake game memory (the exe's image starts at 0x400000 and holds g_game, so the
// game's fixed addresses are plain memory), a fake Playable Eileen and a fake game HUD call that counts the gauges on screen.
// Part 3: the pictures: "hud_test sheet <out.bin> <preview .dds>" draws HudFrame's own triangles (tools\hudplus_render.py reads it).
// Build and run: test\build_hud_test.cmd.
#define WIN32_LEAN_AND_MEAN  // (as sh4windowmod.c: no rpcndr.h, whose "small" is a macro)
#include <windows.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
static unsigned char g_game[0x1800000];
static int g_checks, g_fail;
static int g_ownPlus = 1; static int PrwOwnPlus(void) { return g_ownPlus; }  // v3.115.0 X2: perows.inc: 1 = she can draw a health plus of her own
#define CHECK(c, ...) do { ++g_checks; if (!(c) && ++g_fail < 40) { printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- the stubs (sh4windowmod.c, gameplay.inc, layout.inc, screenfx.inc ...)
#include "../src/ol_words.h"
#include "../src/layout_sim.h"
#define DEV (*(void ***)0x6E7D94)
#define CFG ((BYTE *)0x1091AD0)
static char g_iniPath[MAX_PATH], g_peIni[MAX_PATH], g_log[65536], g_last[1024];
static int g_iniFallback, g_iniCreated, g_logs, g_snapOn;
static void Log(const char *f, ...) { va_list a; va_start(a, f); vsprintf_s(g_last, sizeof g_last, f, a); va_end(a); ++g_logs; if (strlen(g_log) + strlen(g_last) + 2 < sizeof g_log) strcat_s(g_log, sizeof g_log, g_last), strcat_s(g_log, sizeof g_log, "\n"); }
#define LogV Log
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; va_start(a, f); vsprintf_s(g_last, sizeof g_last, f, a); va_end(a); ++g_logs; }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max; }
static void GpLock(void) {}
static void GpUnlock(void) {}
static void IniNotUnderstood(const char *s, const char *k, const char *v, const char *keep) { (void)s, (void)k, (void)v, (void)keep; }
static int GreyRowBuzz(void) { return 0; }
static int StepValue(int v, int count) { (void)v, (void)count; return -1; }
#define MSG_V66 31000
#define V365_BLANK_TEXT ((const BYTE *)"")
static void Encode(BYTE *out, int n, const char *s) { strcpy_s((char *)out, n, s); }
static const DWORD *g_lpTable[LP_MAX];
static int g_lpCount[LP_MAX], g_lpage;
static void FillRow(DWORD *r, const void *in, const void *get, const DWORD *ids, int count, int label, const void *desc) { (void)r, (void)in, (void)get, (void)ids, (void)count, (void)label, (void)desc; }
#include "../src/hudset.inc"
#include "../src/hudstyle_sim.h"
#include "../src/hudbars_sim.h"
#include "../src/hudbox_sim.h"
#include "../src/hudplus_sim.h"
#include "hudplus_raster.h"
static LONG g_fxFrame;
static float g_w = 1920, g_h = 1080;
static int g_wide = 1, g_hudW = HW_43, g_play = 1, g_back = 1, g_hstOff, g_hstEnable = 1, g_atlas = 1, g_drawOk = 1, g_fault, g_vision, g_shown, g_spInstalled = 1;
static DWORD g_spHudFn;
static float FxW(void) { return g_w; }
static float FxH(void) { return g_h; }
static int FxGameplay(void) { return g_play; }
static int FxOnBackBuffer(void *d) { (void)d; return g_back; }
static float HwS(void) { const float s = g_w / g_h * 0.75f; return g_wide && s > 1.001f ? s : 1.0f; }
static int HwMode(void) { return g_hudW; }
static int HstCells(void *d, HstPick *p) { (void)d; if (g_fault == 1) RaiseException(0xC0000005, 0, 0, NULL); if (g_atlas && g_shown) p->style = g_shown; return g_atlas; }
static int g_wantOn, g_wantStyle, g_wants;
static void HstWant(int u, int on, int style) { (void)u; g_wantOn = on, g_wantStyle = style, ++g_wants; }
static int HstVisionNow(float *k) { if (k) *k = 1.0f; return g_vision; }
static HstBatch g_got;                          // the batch HstDraw got
static HstLook g_gotLook;
static int g_draws;
static int HstDraw(void *d, HstBatch *b, const HstLook *l)
{
    (void)d;
    g_got = *b, g_gotLook = *l, ++g_draws;
    if (g_fault == 2) RaiseException(0xC0000005, 0, 0, NULL);
    b->n = b->nseg = 0;
    return g_drawOk;
}
static HplIn g_in;                              // what HplDraw got
static void TestHplDraw(HstBatch *b, const HstLook *l, const HplIn *in) { g_in = *in; HplDraw(b, l, in); }
#define HplDraw TestHplDraw
// Playable Eileen: SH4PE_Enabled (g_peOn), SH4PE_Patches, SH4PE_HudYield
typedef struct { DWORD magic, version; float meter; LONG latched; LONG ringMode; float ringX, ringY, ringR; LONG vanilla; float line, floatReady; } HbPeCurse;  // v3.98.0 HUD: + version 2 .. 4
static HbPeCurse g_curse = { 0, 4, 40.0f, 0, 1, 452.0f, 42.0f, 17.0f, 1, 0.0f, 1.0f };
static int g_iconOk = 1, g_canBelt = 12, g_handAsked;                       // v3.98.0 HUD: hudbelt.inc
static int HbltIconOk(void) { return g_iconOk; }
static void HbltHandReady(void *d) { (void)d; ++g_handAsked; }
static unsigned HbltCan(void) { return (unsigned)g_canBelt; }
static const volatile HbPeCurse *g_hbPe;
static float g_hbPeTh[3] = { 0.35f, 0.50f, 1.0f };
enum { HB_K_CURSE = 3 };
// v3.88 P: the other samples of the Options pages (menupv.inc, menupv_opt.inc): what they read
#include "../src/hbhud_sim.h"
enum { HB_K_BARS = 4 };
enum { HBX_OPAC, HBX_PLACE, HBX_N };
static int g_hbx[HBX_N], g_cursor;
static int HbxGet(int r) { return g_hbx[r]; }
static int ActiveCursor(void) { return g_cursor; }
static BYTE g_olSrc[LP_MAX][OL_ROWS];
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((void *)(ULONG_PTR)s->va, s->stock, s->len); }
#define VT(d, i) ((*(void ***)(d))[i])
static const HstFont *HstFontNow(void) { static const HstFont f; return &f; }
static BYTE *g_gauge2;                          // the file with the game's gauge picture, NULL = not in memory
static BYTE *__cdecl GaugeFile(DWORD id) { return id == 0xF004F1DF ? g_gauge2 : NULL; }
static volatile LONG g_hb[8] = { 0, 0, 0, HB_CMV_ON };
static const char *const kHbStageTag[4] = { "CLEAR", "HAUNTED", "CURSED", "POSSESSED" };
static int g_peOn = -1, g_peMod, g_peYields;
static struct { DWORD magic, version, size, knows; volatile LONG yields; } g_yield = { 'PEHY', 1, 20, 15, 0 };
static void HbPeFind(void) { g_hbPe = g_peMod ? &g_curse : NULL; }
static void HbPeIni(void) {}
static int TpPeOn(void) { return g_peOn; }
static void RgPeState(int *a, int *b, int *c, int *d, int *e) { *a = *b = *d = *e = 1, *c = 0; }
static HMODULE FakeModule(const char *n) { return !strcmp(n, "dsound.dll") && g_peMod ? (HMODULE)1 : NULL; }
static FARPROC FakeProc(HMODULE m, const char *n)
{
    (void)m;
    return !strcmp(n, "SH4PE_HudYield") && g_peYields ? (FARPROC)(void *)&g_yield : !strcmp(n, "SH4PE_Patches") ? (FARPROC)(void *)&g_yield : NULL;
}
// v3.87 M2B: the floating menu (menu.inc, menulive.inc): what hud.inc asks of it
#include "../src/menu_fwd.h"
static int g_mfOpen, g_mfLive, g_mfStands, g_mfPhase = -1, g_mfPage = MFP_HENRY, g_mfWhy;
static int MfOpen(void) { return g_mfOpen; }
static int MfLive(void) { return g_mfLive; }
static int MfStands(void) { return g_mfStands; }
static int MfPhase(void) { return g_mfPhase >= 0 ? g_mfPhase : *(int *)0xFD5C20; }
static int MfFocusPage(void) { return g_mfOpen ? g_mfPage : -1; }
static int g_mfAsked;
static int MfLiveWhyNot(void) { ++g_mfAsked; return g_mfWhy; }  // (reads the game's lists: once an opening, not in every frame)
#define GetModuleHandleA FakeModule
#define GetProcAddress FakeProc
#ifndef MENUPV_BASE
#include "../src/stockbar.inc"  // v4.7.0 HDBAR
#include "../src/menupv.inc"  // v3.88 P
#endif
static float g_being = -1.0f;  // v3.92 PASB: a played being's health
static float PaHealth(void) { return g_being; }
#include "../src/hud.inc"
#undef HplDraw

// ---------------------------------------------------------------- the game's HUD call
static int g_gauge, g_belt, g_peRing, g_stockFault, g_peOwnRing = 1;  // drawn this frame: a gauge that is not ours; belt and cursor; PE's ring
static LONG g_seen;
static void __cdecl StockHud(void)  // 0x4F4A20 with PE's hook at 0x4F4A33: gauge or her plus, both ask the visible word; her ring does not
{
    g_seen = HUD_VISIBLE;
    if (g_stockFault) RaiseException(0xE0000001, 0, 0, NULL);
    if (!HUD_ON) return;
    ++g_belt;
    if (HUD_VISIBLE && (HUD_STORY & 4)) ++g_gauge;
    if (g_peMod && g_peOn == 1 && g_peOwnRing && !(g_peYields && SH4R_Hud.ready && (SH4R_Hud.owns & 2))) ++g_peRing;
}
static void Fresh(int style)
{
    memset(&g_hudSt, 0, sizeof g_hudSt), memset(&g_hudM, 0, sizeof g_hudM), memset(&g_hudHide, 0, sizeof g_hudHide);
    g_hudIn = 1, g_hudOff = g_hudHeld = g_hudSilent = 0, g_hudHold = 0.0f, g_hudWas = -1, g_hudYield = NULL, g_hudPeThere = g_hudPeTried = 0, g_hudShut = 1;
    g_atlas = g_back = g_drawOk = g_play = 1, g_fault = g_vision = g_shown = g_stockFault = 0;
    g_hst[HUDR_BAR] = 1;                       // v4.7.0 HDBAR: Health Bar Original, but for TestStockHd
    g_hst[HUDR_STYLE] = style, SH4R_Hud.ready = 1, SH4R_Hud.can = 15, g_iconOk = 1, g_hudRingPlay = 0;
    HUD_ON = 1, HUD_STORY = 4, HUD_VISIBLE = 1;
    *(int *)0xFD5C20 = 0, *(float *)0x653B8C = 0.7f, *(float *)0x108DC64 = 100.0f, *(float *)0x108DC68 = 0.0f, CFG[9] = 0;
    *(float *)(0x10A0F20 + 8) = 80.0f, *(float *)(0x10A0F20 + 0x2C) = 100.0f, *(float *)(0x10A0F20 + 0x21C) = 0.0f;
    *(int *)0x12E3E2C = 0, *(int *)0x137F98C = 0, *(int *)0x108DC54 = *(int *)0x108DC58 = 0;
    DEV = (void **)0x1234;
    g_spHudFn = (DWORD)(DWORD_PTR)StockHud;
}
static void Pe(int kind)  // HUDP_*
{
    g_peMod = kind != HUDP_NONE, g_peOn = kind == HUDP_NONE ? -1 : kind == HUDP_OFF ? 0 : 1, g_peYields = kind == HUDP_NEW;
    g_yield.knows = 15, g_hudYield = NULL, g_hudPeThere = g_hudPeTried = 0;
}
static int g_ourPlus, g_ourRing;
static int Frame(void)  // 1 = the word is as before afterwards
{
    const LONG was = HUD_VISIBLE;
    const int d = g_draws;
    g_gauge = g_belt = g_peRing = 0, g_seen = -1, g_in.curseOn = 0;
    ++g_fxFrame;
    HudFrame();
    g_ourPlus = g_draws > d && g_hudSilent, g_ourRing = g_draws > d && g_in.curseOn && g_drawOk;  // v3.98.0 HUD: also without the plus
    __try { HudStockCall(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    HudFrameEnd();
    return HUD_VISIBLE == was;
}
// ---------------------------------------------------------------- the tests
static void TestTable(void)
{
    static const unsigned kWant[HUDP_N] = { 1 | 4 | 8, 1 | 4 | 8, 1, 15 }, kStock[HUDP_N] = { 4 | 8, 4 | 8, 0, 2 | 4 | 8 };  // v3.114.0 RING: a new one's ring is ours with Style Stock too
    int pe, st, atlas, fault, gate, i, drawn = 0;
    CHECK(HudPeKind(-1, 0, 0) == HUDP_NONE && HudPeKind(-1, 1, 0) == HUDP_OLD && HudPeKind(0, 1, 1) == HUDP_OFF && HudPeKind(1, 1, 0) == HUDP_OLD && HudPeKind(1, 1, 1) == HUDP_NEW, "the kinds");
    for (pe = 0; pe < HUDP_N; ++pe) {
        CHECK(HudOwnBits(pe, 15, 1, 1) == kWant[pe] && HudOwnBits(pe, 15, 0, 1) == kStock[pe] && HudOwnBits(pe, 15, 3, 0) == (kStock[pe] & ~2u), "row %d of the table", pe);
        CHECK(!(HudOwnBits(pe, 0, 1, 1) & (pe == HUDP_NEW ? 14 : 0)), "a piece she does not know stays hers");
        for (st = 0; st < 5; ++st) for (atlas = 0; atlas < 2; ++atlas) for (fault = 0; fault < 7; ++fault) for (gate = 0; gate < 4; ++gate) {
            int ours, open = gate == 0, ok = 1;
            Fresh(st), Pe(pe);
            g_atlas = atlas;
            HUD_ON = gate != 1, HUD_STORY = gate == 2 ? 0 : 4, HUD_VISIBLE = gate != 3;
            g_fault = fault <= 2 ? fault : 0, g_drawOk = fault != 3, g_back = fault != 4, g_hstOff = fault == 5;
            if (fault == 6) *(float *)(0x10A0F20 + 0x2C) = 0.0f;
            for (i = 0; i < 40; ++i) {              // (the ring fades in over some frames)
                if (i) Sleep(0);
                drawn = g_draws;                    // v3.98.0 HUD
                ok &= Frame();
                ours = open && st > 0 && atlas && !fault;
                if (g_ourPlus != ours || g_gauge != (open && !ours) || g_belt != (gate != 1)) break;
            }
            CHECK(i == 40, "PE %d style %d atlas %d fault %d gate %d frame %d: ours %d, other gauge %d, belt %d", pe, st, atlas, fault, gate, i, g_ourPlus, g_gauge, g_belt);
            CHECK(ok, "PE %d style %d fault %d: the word is as before", pe, st, fault);
            {   // v3.98.0 HUD: her ring does not ask the story bit nor the gauge's word (gates 2, 3): then ours stands without the plus. Never two, never none
                const int can = pe == HUDP_NEW && atlas && (!fault || (fault == 6 && (gate > 1 || !st)));
                CHECK(g_peRing == (gate != 1 && (pe == HUDP_OLD || (pe == HUDP_NEW && !can))), "PE %d style %d fault %d gate %d: her curse ring %d (ours %d)", pe, st, fault, gate, g_peRing, can);
                CHECK(gate == 1 || !can || (g_draws > drawn && (SH4R_Hud.owns & 2)), "PE %d style %d fault %d gate %d: ours is not there", pe, st, fault, gate);
            }
            CHECK(g_hudOff == ((st > 0 && fault == 1) || (pe == HUDP_NEW && gate != 1 && (fault == 1 || (fault == 2 && atlas))) || (st > 0 && open && fault == 2 && atlas)), "off after a fault only");
            CHECK((SH4R_Hud.owns & 3) == (!ours ? !st && pe == HUDP_NEW && atlas && (!fault || fault == 6) ? 2 : 0 : pe == HUDP_NEW ? 3 : 1) || !open, "the export says what this frame drew: %ld", SH4R_Hud.owns);
            g_hstOff = 0;
        }
    }
    // the ring appears for a new Playable Eileen, and only there
    for (pe = 0; pe < HUDP_N; ++pe) {
        Fresh(1), Pe(pe);
        for (i = 0; i < 60; ++i) Sleep(5), Frame();
        CHECK(g_ourRing == (pe == HUDP_NEW) && g_peRing == (pe == HUDP_OLD), "PE %d: our ring %d, hers %d", pe, g_ourRing, g_peRing);
        if (pe == HUDP_NEW) {
            CHECK(g_in.curseOn && !strcmp(g_in.curseTag, "PLAYER") && g_in.curseStage == 1 && fabsf(g_in.curse - 0.40f) < 0.001f, "her curse: stage %d %.2f", g_in.curseStage, g_in.curse);
            g_hb[HB_K_CURSE] = HB_CMV_OFF, Frame();  // v3.98.0 HUD: our row is companion Eileen's ring; the player's follows her own row
            CHECK(g_ourRing, "our Curse Meter Off: hers stays");
            g_hb[HB_K_CURSE] = HB_CMV_ON, g_curse.ringMode = 0, Frame();
            CHECK(!g_ourRing && !g_peRing, "her Curse Meter Off: none");
            g_curse.ringMode = 2, g_curse.meter = 0.0f;
            for (i = 0; i < 300 && (!i || g_ourRing); ++i) Sleep(10), Frame();
            CHECK(!g_ourRing, "With Curse at zero: it fades out");
            g_curse.ringMode = 1, g_curse.meter = 40.0f;
        }
    }
    // switching Playable Eileen in play, and the logs: one line a change
    Fresh(4), Pe(HUDP_NEW), g_logs = 0, g_hudQOwn = 0;
    for (i = 0; i < 20; ++i) Frame();
    g_peOn = 0;
    for (i = 0; i < 20; ++i) Frame();
    g_peOn = 1;
    for (i = 0; i < 20; ++i) Frame();
    CHECK(g_logs >= 3 && g_logs <= 4, "%d lines for three states", g_logs);
    CHECK(HudOwns(4) && HudOwns(8) && HudOwns(2), "a new one leaves all four");
    // v3.115.0 X2: HUD Style Stock: up to her v1.57.0 her own plus stands there, from v1.58.0 on the game's gauge; her table can come after the first line
    Fresh(0), Pe(HUDP_NEW), g_hudWas = -1, g_ownPlus = 1; Frame();
    CHECK(strstr(g_last, "health Playable Eileen's (HUD Style Stock"), "v1.57.0: %s", g_last);
    i = g_logs, g_ownPlus = 0; Frame(), Frame();
    CHECK(g_logs == i + 1 && strstr(g_last, "Playable Eileen On: health the game's gauge (HUD Style Stock") && strstr(g_last, "player's curse ring SH4 Refined's"), "v1.58.0: %d, %s", g_logs - i, g_last);
    g_peOn = 0; Frame(); i = g_logs, g_ownPlus = 1; Frame(); CHECK(g_logs == i && strstr(g_last, "health the game's gauge"), "Off: %s", g_last);
    Fresh(4), Pe(HUDP_NEW), Frame();
    g_yield.knows = 1;
    CHECK(!HudOwns(4) && !HudOwns(2) && HudOwns(1), "knows: only the plus");
    Pe(HUDP_NONE);
}
// v3.98.0 HUD: what she gives, what she gets back, and the ring from her export
static void TestHers(void)
{
    static const float own[3] = { 0.35f, 0.50f, 1.0f };
    static const struct { float v; int st; } kSt[] = { { 0, 0 }, { 24.9f, 0 }, { 25, 1 }, { 49.9f, 1 }, { 50, 2 }, { 69.9f, 2 }, { 70, 3 }, { 99, 3 }, { 100, 3 } };
    HudCurseSrc s;
    HudCurseNow c;
    int i, pe, bit, n;
    // `can` and the icon take a piece back only from a Playable Eileen who can draw it herself
    for (pe = 0; pe < HUDP_N; ++pe) for (i = 0; i < 16; ++i) for (n = 0; n < 2; ++n) for (bit = 0; bit < 16; ++bit) {
        const unsigned o = HudOwnCan((unsigned)i, pe, (unsigned)bit, n);
        CHECK(o == (unsigned)(pe != HUDP_NEW ? i : i & bit & (n ? 15 : 7)), "can %d, icon %d, kind %d: %u of %d", bit, n, pe, o, i);
    }
    Fresh(1), Pe(HUDP_NEW), Frame();
    CHECK((SH4R_Hud.owns & 15) == 15, "all four ours: %ld", SH4R_Hud.owns);
    g_iconOk = 0, Frame();
    CHECK((SH4R_Hud.owns & 15) == 7 && (SH4R_Hud.drawn & 8) == 0 && !HudOwns(8), "no hand: bit 8 is hers in the same frame: %ld", SH4R_Hud.owns);
    g_iconOk = 1, SH4R_Hud.can = 11, Frame();
    CHECK((SH4R_Hud.owns & 15) == 11 && !HudOwns(4), "the colours' sites are not ours: bit 4 is hers: %ld", SH4R_Hud.owns);
    g_yield.knows = 9, SH4R_Hud.can = 15, Frame();
    CHECK((SH4R_Hud.owns & 15) == 9 && !g_ourRing && g_peRing == 1, "v1.45.0 (knows 9): as in v3.97.0: %ld", SH4R_Hud.owns);
    n = g_handAsked, Frame(); CHECK(g_handAsked == n + 1, "the hand is made early for her");
    g_yield.knows = 1, n = g_handAsked, Frame(); CHECK(g_handAsked == n, "not when she keeps the icon");
    for (pe = 0; pe < HUDP_NEW; ++pe) { Fresh(1), Pe(pe), g_iconOk = 0, SH4R_Hud.can = 0, n = g_handAsked, Frame(); CHECK((SH4R_Hud.owns & 15) == (pe == HUDP_OLD ? 1 : 13) && g_handAsked == n, "kind %d: as in v3.97.0: %ld", pe, SH4R_Hud.owns); }
    // the export's numbers
    memset(&s, 0, sizeof s), s.version = 4, s.mode = 1, s.x = 300, s.y = 200, s.r = 25.5f, s.vanilla = 1, s.line = 35, s.ready = 0.4f;
    for (i = 0; i < (int)(sizeof kSt / sizeof kSt[0]); ++i) {
        s.meter = kSt[i].v, HudCurseRead(&c, &s, own, 0, 1, 2, 3);
        CHECK(HbCurseStage(c.v, c.th) == kSt[i].st, "stage at %.1f: %d", s.meter, HbCurseStage(c.v, c.th));
    }
    CHECK(c.mode == 1 && c.x == 300 && c.y == 200 && fabsf(c.size - 1.5f) < 1e-6f && fabsf(c.line - 0.35f) < 1e-6f && c.ready == 0.4f, "place, size, mark, eye");
    s.latched = 1, s.meter = 3, HudCurseRead(&c, &s, own, 0, 1, 2, 3); CHECK(c.v == 1.0f, "latched is full"); s.latched = 0, s.meter = 40;
    s.version = 3, HudCurseRead(&c, &s, own, 0, 1, 2, 3); CHECK(c.ready == 1.0f && c.line > 0.3f && c.th[0] == 0.25f, "version 3 has no floatReady");
    s.vanilla = 0, HudCurseRead(&c, &s, own, 1, 1, 2, 3); CHECK(c.mode == 0, "no curse in this session: no ring");
    s.version = 2, HudCurseRead(&c, &s, own, 0, 1, 2, 3); CHECK(c.mode == 1 && c.line == 0 && c.ready == 1 && !memcmp(c.th, own, sizeof own) && c.x == 300, "version 2: her own marks, as before");
    s.version = 1, HudCurseRead(&c, &s, own, 2, 1, 2, 3); CHECK(c.mode == 2 && c.x == 1 && c.y == 2 && c.size == 3, "version 1: our row and place");
    s.version = 4, s.vanilla = 1, s.x = (float)sqrt(-1.0), s.line = s.ready = s.x, HudCurseRead(&c, &s, own, 2, 1, 2, 3);
    CHECK(c.x == 1 && c.size == 3 && c.line == 0 && c.ready == 1, "no number: our place, no mark, an open eye");
    // ... on the screen: her place, the mark and the eye reach the drawing; the item ring's picture (phase 2) and the photo of a pause have no ring
    Fresh(1), Pe(HUDP_NEW), g_curse.ringX = 60, g_curse.ringY = 400, g_curse.ringR = 34, g_curse.line = 20, g_curse.floatReady = 0.25f;
    for (i = 0; i < 20; ++i) Sleep(5), Frame();
    CHECK(g_ourRing && g_in.hid.curseX == 60 && g_in.hid.curseY == 400 && g_in.hid.curseSize == 2 && fabsf(g_in.curseLine - 0.2f) < 1e-6f && fabsf(g_in.curseRest - 0.75f) < 1e-6f && g_in.curseTh[2] == 0.70f, "drawn from her numbers");
    HUD_VISIBLE = 0, Frame(); CHECK(g_ourRing && !g_ourPlus && !g_gauge && !g_peRing && g_in.alpha == 0.0f && g_got.n > 0, "the gauge's word 0: the ring alone, once"); HUD_VISIBLE = 1;
    *(int *)0xFD5C20 = 2, Frame(); CHECK(g_ourPlus && !g_ourRing, "the item ring: the plus only"); *(int *)0xFD5C20 = 0;
    *(int *)0x12E3E2C = 1, Frame(); CHECK(g_ourPlus && !g_ourRing, "a pause's photo: the plus only"); *(int *)0x12E3E2C = 0;
    g_curse.ringX = 452, g_curse.ringY = 42, g_curse.ringR = 17, g_curse.line = 0, g_curse.floatReady = 1;
    // Hide Gauge: a gap in the drawing brings it back asleep, as hers; the floating menu's living picture does not
    CFG[9] = 1, *(float *)0x653B8C = 0.0f, Frame(), Sleep(300), Frame(); CHECK(!g_in.curseOn,  "after a gap: asleep");
    // v4.5.0 RING: Henry was played in between: the ring begins anew and shows itself, as hers does; the next gap puts it to sleep again
    Pe(HUDP_OFF); for (i = 0; i < 3; ++i) Sleep(5), Frame();
    CHECK(!g_in.curseOn && g_hudRingHenry, "Henry: no ring");
    Sleep(300), Pe(HUDP_NEW); for (i = 0; i < 20; ++i) Sleep(5), Frame();
    CHECK(g_in.curseOn && g_ourRing && !g_hudRingHenry && g_in.curseA > 0.2f, "the switch to her with Hide Gauge on: shown at once (%.2f)", g_in.curseA);
    Sleep(300), Frame(); CHECK(!g_in.curseOn, "a gap after that: asleep");
    { int h = 1; CHECK(HudRingBegin(&h, 1, 1) == HUDG_ANEW && !h && HudRingBegin(&h, 1, 1) == HUDG_SLEEP && HudRingBegin(&h, 1, 0) == HUDG_ON && HudRingBegin(&h, 0, 1) == HUDG_ON, "how the ring begins"); h = 1; CHECK(HudRingBegin(&h, 1, 0) == HUDG_ON && !h, "Hide Gauge off: as before, and the mark is used up"); }
    { int h = 0; HudRingWho(&h, HUDP_OLD), HudRingWho(&h, HUDP_NEW); CHECK(!h, "hers"); HudRingWho(&h, HUDP_NONE); CHECK(h, "nobody's"); h = 0, HudRingWho(&h, HUDP_OFF); CHECK(h, "Henry's"); }
    Fresh(1), Pe(HUDP_NONE);
}
static void TestWord(void)
{
    Fresh(1);
    CHECK(Frame() && g_seen == 0 && g_ourPlus, "in our frame the game's call sees 0");
    HUD_VISIBLE = 7;
    CHECK(Frame() && g_seen == 0 && HUD_VISIBLE == 7, "its own value comes back");
    g_stockFault = 1;
    CHECK(Frame() && HUD_VISIBLE == 7 && !g_hudHeld, "a fault inside the game's call: put back");
    g_stockFault = 0;
    g_hudHeld = 1, g_hudKept = 1, HUD_VISIBLE = 0;      // a longjmp out of it
    HudFrame();
    CHECK(HUD_VISIBLE == 1 && !g_hudHeld && g_hudSilent, "the next frame puts it back and draws");
    g_hudHeld = 1, HUD_ON = 0, HUD_VISIBLE = 0;
    HudFrame();
    CHECK(HUD_VISIBLE == 0 && !g_hudSilent && g_hudHeld, "while the game has its HUD shut: left alone, still remembered");
    HUD_ON = 1;
    HudFrame();
    CHECK(HUD_VISIBLE == 1 && !g_hudHeld && g_hudSilent, "the HUD opens again: put back in that frame (v3.86 CR)");
    Fresh(1), g_spInstalled = 1, Frame(), g_hst[HUDR_STYLE] = 0;
    CHECK(Frame() && g_seen == 1 && g_gauge == 1 && g_wantOn == 0, "Style to Stock with the HUD on: the stock gauge in the same frame");
    g_hst[HUDR_STYLE] = 2, g_shown = 1;
    CHECK(Frame() && g_ourPlus && g_gotLook.style == 1 && g_wantOn == 1 && g_wantStyle == 2, "a new style is made: the old one stays on screen");
    g_shown = 0, DEV = NULL;
    CHECK(Frame() && g_gauge == 1, "no device: the stock gauge");
}
// v3.88 P: the samples that are not the health plus. A stand-in for the game's gauge picture lies in memory as its file does
static int SampleN(int page, int row) { int d = g_draws; g_lpage = page, g_cursor = row, ++g_fxFrame, g_got.n = g_got.nseg = 0, HudSampleDraw(); return g_draws == d + 1 ? g_got.n : -1; }
static int Users(void) { int i, n = 0; for (i = 0; i < g_got.nseg; ++i) n += g_got.seg[i].tex == HST_USER; return n; }
// v3.91 LOOK: the light of the sample after frames of 40 ms with the cursor on a row
static double SampleLight(int row, int frames)
{
    double s = 0.0;
    int i;
    for (; frames > 0; --frames) Sleep(40), SampleN(LP_HUD, row);
    for (i = 0; i < g_got.n; ++i) s += (g_got.v[i].c & 255) + (g_got.v[i].c >> 8 & 255) + (g_got.v[i].c >> 16 & 255);
    return s;
}
static void TestSampleRow(void)      // the chosen row's own moment is there at once, then the round goes on
{
    static DWORD tab[7 * 8];
    const LONG keep = g_hst[HUDR_CHARGE];
    double still, charge, health;
    Fresh(1), g_lpage = LP_HUD, g_fxFrame += 10;
    tab[0] = (DWORD)(ULONG_PTR)HstIn0, tab[7 * 3] = (DWORD)(ULONG_PTR)kHstIn[HUDR_COLOUR], tab[7 * 5] = (DWORD)(ULONG_PTR)kHstIn[HUDR_CHARGE];
    g_lpTable[LP_HUD] = tab, g_lpCount[LP_HUD] = 8;
    still = SampleLight(0, 10), charge = SampleLight(5, 10);
    CHECK(charge > 1.05 * still, "Charge Ring chosen: the ring is lit within half a second (%.0f, before %.0f)", charge, still);
    health = SampleLight(3, 10);
    CHECK(health < 0.97 * charge, "Health Colour chosen: full health, no charge (%.0f, with a charge %.0f)", health, charge);
    charge = SampleLight(5, 1), charge = SampleLight(5, 9), g_hst[HUDR_CHARGE] = 1, still = SampleLight(5, 10);
    CHECK(still > 0.0 && g_got.n > 0, "another value of the row: the sample goes on");
    g_hst[HUDR_CHARGE] = keep, g_lpTable[LP_HUD] = NULL, g_lpCount[LP_HUD] = 0;
}
static void TestSamples(void)
{
    static BYTE bank[0x400];
    static const int kW[5] = { 640, 960, 1280, 1720, 2560 }, kH[5] = { 480, 720, 720, 720, 720 };
    const LONG was[2] = { g_hb[HB_K_CURSE], g_hb[HB_K_BARS] };
    int a, b, c, plus, i, k, t;
    BYTE *const p = (BYTE *)0x5736D0;
    DWORD o;
    VirtualProtect(p, 16, PAGE_EXECUTE_READWRITE, &o), p[0] = 0xE9, *(int *)(p + 1) = (int)((BYTE *)GaugeFile - (p + 5));
    {   // v3.88 MERGE: the read queue is empty (0x573370 is a jump to 0x569520)
        BYTE *const q = (BYTE *)0x573370, *const r = (BYTE *)0x569520;
        VirtualProtect(q, 16, PAGE_EXECUTE_READWRITE, &o), memcpy(q, "\xE9\xAB\x61\xFF\xFF", 5), VirtualProtect(r, 16, PAGE_EXECUTE_READWRITE, &o), memcpy(r, "\xB8\x01\x00\x00\x00\xC3", 6);
    }
    *(short *)bank = 1, *(DWORD *)(bank + 0x10) = 0x100, *(DWORD *)(bank + 0x14) = 0x180, *(WORD *)(bank + 0x100) = *(WORD *)(bank + 0x104) = 256, *(DWORD *)(bank + 0x18C) = 0x40, *(DWORD *)(bank + 0x1C0 + 0x1C) = 0x1234;
    Fresh(1), g_olSrc[LP_HUD][6] = OLS_CURSE;
    plus = SampleN(LP_HUD, 0);
    g_hb[HB_K_CURSE] = HB_CMV_OFF, a = SampleN(LP_HUD, 6), g_hb[HB_K_CURSE] = HB_CMV_ON, b = SampleN(LP_HUD, 6), g_hb[HB_K_CURSE] = HB_CMV_WITH, c = SampleN(LP_HUD, 6);
    // v3.91 LOOK (the user: "Colours and samples"): the row starts with a curse, so Always and With Curse begin alike; they differ in the round's empty stage
    CHECK(a > 0 && b > 0 && c > 0 && a != b && b == c && a != plus && b != plus, "Curse Meter chosen: a ring by its value, with a curse at once (%d %d %d, plus %d)", a, b, c, plus);
    {
        PvwSet s;
        float v[4];
        int st[4], n, at;
        PvwRead(&s, MPV_CURSE, DEV), n = PvwStages(s.th, v, st), at = (int)(PvwCurseFrom(s.th) * (float)n);
        CHECK(n >= 2 && at > 0 && at < n && st[at] == 2 && v[at] > 0.0f, "the round starts at stage %d of %d", at, n);
    }
    CHECK(SampleN(LP_HUD, 5) > 0 && g_got.n != c, "the row above: the plus again");
    g_hb[HB_K_BARS] = 0, a = SampleN(LP_HEALTHBARS, 0), g_hb[HB_K_BARS] = 1, b = SampleN(LP_HEALTHBARS, 0), g_hb[HB_K_BARS] = 2, c = SampleN(LP_HEALTHBARS, 1);
    CHECK(a > 0 && a < b && b < c, "Health Bars: Off, Locked Target, All Near (%d %d %d)", a, b, c);
    g_hst[HUDR_STYLE] = 0, g_gauge2 = bank;
    CHECK(SampleN(LP_HUD, 0) > 0 && Users() >= 1, "Style Stock: the game's gauge"); CHECK(SampleN(LP_HUDCOL, 0) > 0 && Users() >= 1, "... on Colours");
    a = SampleN(LP_HUD, 0), g_peOn = 1;  // v3.90 HUD (the user, 2026-12-25): the same with Playable Eileen on, no words
    CHECK(HudPe() == HUDP_OLD && SampleN(LP_HUD, 0) == a && Users() >= 1, "... and with Playable Eileen on (%d vertices, not %d)", g_got.n, a);
    g_peOn = -1;
    CHECK(SampleN(LP_HUD, 6) > 0 && !Users(), "... and the ring on its row");
    g_gauge2 = NULL; CHECK(SampleN(LP_HUD, 0) > 0 && !Users(), "without its picture: words");
    g_hst[HUDR_STYLE] = 1;
    // every shape and moment: whole, on the screen, above the description; with the page's fade
    for (i = 0; i < 5; ++i) for (k = 0; k < 6; ++k) for (t = 0; t < 4; ++t) {
        float lx = 1e9f, hx = -1e9f, hy = -1e9f; int q;
        g_w = (float)kW[i], g_h = (float)kH[i], g_hb[HB_K_BARS] = k % 3, g_hb[HB_K_CURSE] = k % 3, g_hbx[HBX_PLACE] = t == 3 ? HBP_HUD : 0;
        Sleep(2), SampleN(k < 3 ? LP_HEALTHBARS : LP_HUD, k < 3 ? 0 : 6);
        for (q = 0; q < g_got.n; ++q) if (g_got.v[q].c) lx = min(lx, g_got.v[q].x), hx = max(hx, g_got.v[q].x), hy = max(hy, g_got.v[q].y);
        CHECK(g_got.n > 20 && !g_got.lost && lx >= 0 && hx <= g_w && hy <= 350.0f / 448 * g_h, "%g x %g, case %d: %d vertices, %d lost, x %g..%g, down to %g", g_w, g_h, k, g_got.n, g_got.lost, lx, hx, hy * 448 / g_h);
    }
    g_w = 1920, g_h = 1080, g_hbx[HBX_PLACE] = 0;
    b = g_draws, *(int *)0x12E3E2C = 1, SampleN(LP_HEALTHBARS, 0), *(int *)0x12E3E2C = 0, g_back = 0, SampleN(LP_HEALTHBARS, 0), g_back = 1, *(int *)0x137F98C = 0x80, SampleN(LP_HEALTHBARS, 0), *(int *)0x137F98C = 0;
    CHECK(g_draws == b, "not in the frame a photo is taken in, off the screen, or on a black page");
    g_hb[HB_K_CURSE] = was[0], g_hb[HB_K_BARS] = was[1], g_cursor = 0;
}
static void TestValues(void)
{
    float h = 0.0f, hp;
    int i;
    CHECK(HudCharge(100, 99.6f, 100.0f) == 1.0f && HudCharge(100, 99.6f, 90.0f) < 1.0f && HudCharge(100, 0, 100) == 0.0f && HudCharge(0, 5, 0) == 0.0f && HudCharge(100, 130, 0) == 1.0f, "a full charge is exactly 1");
    CHECK(HudHealth(50, 100, &hp) && hp == 0.5f && HudHealth(-3, 100, &hp) && hp == 0.0f && HudHealth(300, 100, &hp) && hp == 1.0f && !HudHealth(5, 0, &hp) && !HudHealth((float)sqrt(-1.0), 100, &hp), "health");
    CHECK(HudFade(0.7f, 0.0f, &h) == 1.0f && HudFade(0.35f, 0.0f, &h) == 0.5f && HudFade(0.1f, 0.5f, &h) == 0.5f && HudFade(0.6f, 0.5f, &h) > 0.85f && HudFade(0.0f, 0.0f, &h) == 0.0f, "Hide Gauge's fade, held by a charge");
    Fresh(1);
    *(float *)0x108DC68 = 99.2f, *(float *)(0x10A0F20 + 0x21C) = 100.0f, *(float *)0x653B8C = 0.0f;
    Frame();
    CHECK(g_hudSt.full || g_ourPlus, "the state takes the charge");
    CHECK(g_ourPlus && g_gauge == 0 && g_in.alpha == 0.0f, "faded out is in charge too: no stock gauge");
    // the picture's place: corner, squeeze, HUD Width; the look of the paused picture
    Fresh(1), g_w = 5120, g_h = 1440, g_hudW = HW_FULL, Frame();
    CHECK(fabsf(g_in.squeeze - 2.6667f) < 0.001f && g_in.shift > 200.0f, "32:9: squeeze %.3f shift %.1f", g_in.squeeze, g_in.shift);
    g_w = 1920, g_h = 1080, g_hudW = HW_43;
    g_vision = HBT_NV, Frame();
    CHECK(g_gotLook.vision == HBT_NV, "Night Vision's look");
    *(int *)0xFD5C20 = 2, g_vision = HBT_STOCK, Frame();
    CHECK(g_gotLook.vision == HBT_NV, "over the frozen picture: its look");
    *(int *)0xFD5C20 = 0, Frame();
    CHECK(g_gotLook.vision == HBT_STOCK, "back in play");
    g_hst[HUDR_SIZE] = 6, g_hst[HUDR_OPAC] = 5, g_hst[HUDR_COLOUR] = 3, Frame();
    CHECK(g_in.size == 2.0f && fabsf(g_gotLook.a - 0.5f) < 0.001f, "Size and Opacity draw: %.2f %.2f", g_in.size, g_gotLook.a);
    g_hst[HUDR_SIZE] = 2, g_hst[HUDR_OPAC] = 0, g_hst[HUDR_COLOUR] = 0;
    for (i = 0; i < 1800; ++i) {
        float a, c;
        HudSampleAt((float)i * 0.01f, &a, &c);
        if (!(a >= 0.0f && a <= 1.0f && c >= 0.0f && c <= 1.0f)) break;
    }
    CHECK(i == 1800, "the sample stays in 0..1");
    // the sample on its pages
    Fresh(1), g_lpage = LP_HUD, i = g_draws, ++g_fxFrame, HudSampleDraw();
    CHECK(g_draws == i + 1 && g_got.n > 0, "drawn on HUD");
    for (g_lpage = 0; g_lpage < LP_MAX; ++g_lpage) if (g_lpage != LP_HUD && g_lpage != LP_HUDCOL && g_lpage != LP_HEALTHBARS && g_lpage != LP_HDPICS) HudSampleDraw();  // v3.88 P: Health Bars has one now
    CHECK(g_draws == i + 1, "on no other page");
    g_lpage = LP_HUDCOL, HudSampleDraw();
    CHECK(g_draws == i + 2, "drawn on HUD > Colours");
    TestSamples();                              // v3.88 P: Style Stock (no sample before), Curse Meter, Health Bars
    TestSampleRow();                            // v3.91 LOOK
    g_lpage = LP_HUDCOL, i = g_draws - 2, *(int *)0x137F98C = 0x80, HudSampleDraw(), *(int *)0x137F98C = 0, g_atlas = 0, HudSampleDraw();
    CHECK(g_draws == i + 2, "not on a black page or without pictures");
}
// v3.87 M2B: the floating menu over play. what: the words as the game and menulive.inc have them in that frame
enum { M_PLAY, M_ASK, M_PHOTO, M_LIVE };        // play | the frame its photo is taken in | the photo is shown | the living picture (window B)
static void Menu(int what)
{
    g_mfOpen = what != M_PLAY, g_mfLive = what == M_LIVE, g_mfStands = what == M_LIVE || (what == M_PHOTO && !g_mfWhy);
    g_mfPhase = what == M_LIVE ? 2 : -1;        // (the true phase; the raw word is 0 in window B)
    HUD_ON = what == M_PLAY, *(int *)0xFD5C20 = what == M_PHOTO ? 2 : 0, *(int *)0x12E3E2C = what == M_ASK ? 1 : what == M_PHOTO ? 2 : 0;
}
#define HP(v) (*(float *)(0x10A0F20 + 8) = (v))
static void Rest(void) { int k; for (k = 0; k < 40; ++k) Sleep(8), Frame(); }
static void TestMenu(void)
{
    static const BYTE kRow[6] = { HUDR_COLOUR, HUDR_LINE, HUDR_RING, HUDR_SIZE, HUDR_OPAC, HUDR_STYLE };
    HplState was;
    HstVtx *v;
    int st, i, r, n, blink = 0;
    Pe(HUDP_NONE);
    for (st = 1; st < 5; ++st) {
        // in and out over the living picture: ours in every frame but the photo's, which has it in the picture; no stock gauge anywhere
        Fresh(st), Menu(M_PLAY), Rest();
        Menu(M_ASK), Frame();
        CHECK(g_ourPlus && !g_gauge, "style %d: still there in the frame the photo is taken in", st);
        Menu(M_PHOTO), Frame();
        CHECK(!g_ourPlus && !g_gauge && !g_hudShut, "style %d: not drawn over the photo", st);
        was = g_hudSt, n = g_mfAsked;
        for (i = 0; i < 30; ++i) { Menu(M_LIVE), Sleep(4); if (!Frame() || !g_ourPlus || g_gauge || g_in.alpha != 1.0f) ++blink; }
        CHECK(!blink && g_mfAsked == n, "style %d: the plus stands in every living frame (%d not; %d questions)", st, blink, g_mfAsked - n);
        CHECK(g_hudSt.t == was.t && g_hudSt.level == was.level && g_hudSt.caust == was.caust && g_hudSt.charge == was.charge, "style %d: no time passes in it", st);
        // the rows show in the next frame
        for (r = 0; r < 6; ++r) {
            const LONG old = g_hst[kRow[r]];
            v = (HstVtx *)malloc(sizeof g_hudV), memcpy(v, g_hudV, sizeof g_hudV);
            g_hst[kRow[r]] = kRow[r] == HUDR_STYLE ? 1 + st % 4 : kRow[r] == HUDR_SIZE ? 6 : 4, Frame();
            CHECK(g_ourPlus && memcmp(v, g_hudV, sizeof g_hudV), "style %d: row %d is seen at once", st, kRow[r]);
            g_hst[kRow[r]] = old, free(v), Frame();
        }
        g_hst[HUDR_CHARGE] = HPL_CHARGE_OFF, Frame(), n = g_in.chargeVis == 0.0f, g_hst[HUDR_CHARGE] = HPL_CHARGE_ALWAYS, Frame();
        CHECK(n && g_in.chargeVis == 1.0f, "style %d: Charge Ring at once", st);
        g_hst[HUDR_REGEN] = HPL_REGEN_ALWAYS, Frame(), n = g_in.always == 1.0f && g_in.regenAny == 1.0f, g_hst[HUDR_REGEN] = HPL_REGEN_ON, Frame();
        CHECK(n && g_in.always == 0.0f && g_in.regenAny == 0.0f, "style %d: Regen Effect at once", st);
        // health from a row: no hit, no heal, no trail; and none when play goes on. A real hit afterwards is one
        for (i = 0; i < 6; ++i) {
            HP(i & 1 ? 95.0f : 20.0f), Frame();
            CHECK(g_in.flash == 0.0f && g_in.heal == 0.0f && fabsf(g_in.shown - *(float *)(0x10A0F20 + 8) / 100.0f) < 1e-4f && g_in.lost == g_in.shown && !g_hudSt.rises, "style %d: a row's health is simply there (%d: flash %.2f heal %.2f shown %.2f)", st, i, g_in.flash, g_in.heal, g_in.shown);
        }
        Menu(M_PLAY), Frame();
        CHECK(g_ourPlus && g_in.flash == 0.0f && g_in.heal == 0.0f && !g_gauge, "style %d: nor when play goes on", st);
        HP(70.0f), Frame();
        CHECK(g_in.flash > 0.5f, "style %d: a hit in play still flashes (%.2f)", st, g_in.flash);
        // a hit just before the menu: its flash and trail stand and go on afterwards
        Menu(M_LIVE), Frame(), was = g_hudSt, Sleep(20), Frame();
        CHECK(g_hudSt.flash == was.flash && g_hudSt.flash > 0.3f && g_hudSt.ghost == was.ghost && g_hudSt.ghostHold == was.ghostHold, "style %d: an old hit stands", st);
        Menu(M_PLAY), Sleep(30), Frame(), Frame();
        CHECK(g_hudSt.flash < was.flash, "style %d: ... and goes on", st);
        // over the frozen photo (LivePicture=0): not drawn; health from a row plays nothing on the way out
        HP(80.0f), Rest(), g_mfWhy = 1, Menu(M_ASK), Frame();
        CHECK(!g_ourPlus && !g_gauge, "style %d: the photo is taken without it, as every pause's", st);
        for (i = 0; i < 5; ++i) Menu(M_PHOTO), Frame(), blink += g_ourPlus || g_gauge;
        HP(30.0f), Frame(), Menu(M_PLAY), g_mfWhy = 0, Frame();
        CHECK(!blink && g_ourPlus && g_in.flash == 0.0f && fabsf(g_in.shown - 0.3f) < 1e-3f, "style %d: back from the photo: no hit (%.2f, %.2f)", st, g_in.flash, g_in.shown);
    }
    // the HUD page: a sample also where the game hides its gauge (story bit, visible word, Hide Gauge); on every other page as the game has it
    for (i = 0; i < 3; ++i) for (n = 0; n < 2; ++n) {
        Fresh(1), Menu(M_LIVE), g_mfPage = n ? MFP_HUD : MFP_CAMERA;
        if (i == 0) HUD_STORY = 0; else if (i == 1) HUD_VISIBLE = 0; else *(float *)0x653B8C = 0.0f;
        CHECK(Frame() && (i == 2 ? g_ourPlus && g_in.alpha == (n ? 1.0f : 0.0f) : g_ourPlus == n), "hidden by %d, HUD page %d: plus %d alpha %.1f", i, n, g_ourPlus, g_in.alpha);
        Menu(M_PLAY), Frame();
        CHECK(i == 2 ? g_in.alpha == 0.0f : !g_ourPlus, "and in play hidden as before (%d)", i);
    }
    g_mfPage = MFP_HENRY;
    // Style Stock: the menu shows no gauge of ours, and the game's own stays shut
    Fresh(0), Menu(M_LIVE), g_mfPage = MFP_HUD, Frame();
    CHECK(!g_ourPlus && !g_gauge, "Stock under the menu: neither");
    g_mfPage = MFP_HENRY;
    // window B did not open in this frame (a fault, a photo put back): nothing is drawn over what is there
    Fresh(1), Menu(M_LIVE), *(int *)0xFD5C20 = 2, Frame();
    CHECK(!g_ourPlus, "living, but this frame is the photo: not drawn");
    // the player's curse ring (a new Playable Eileen): there at once, never put to sleep by Hide Gauge at the opening
    Fresh(1), Pe(HUDP_NEW), g_curse.meter = 40.0f, Menu(M_PLAY), Frame(), g_curse.ringMode = 0, Menu(M_LIVE), Frame(), n = g_ourRing, g_curse.ringMode = 1, Frame();
    CHECK(!n && g_ourRing && g_in.curseA > 0.2f, "Curse Meter shows at once (%.2f)", g_in.curseA);
    Pe(HUDP_NONE), Menu(M_PLAY), g_mfPhase = -1;
    // the visions: the living picture's own look, not the last frame of play's
    Fresh(1), Frame(), g_vision = HBT_NV, Menu(M_LIVE), Frame();
    CHECK(g_gotLook.vision == HBT_NV, "a filter changed in the menu: its look at once");
    // the game's HUD call did not return (v3.86 CR's case) and the menu comes up: its frames, with the HUD shut, must not forget the word
    Fresh(1), g_hudHeld = 1, g_hudKept = 1, HUD_VISIBLE = 0;
    for (i = 0; i < 3; ++i) Menu(M_LIVE), HudFrame();
    CHECK(HUD_VISIBLE == 0 && g_hudHeld, "a lost HUD word under the menu: still remembered");
    Menu(M_PLAY), HudFrame();
    CHECK(HUD_VISIBLE == 1 && !g_hudHeld && g_hudSilent, "... and put back in the first frame of play");
    Fresh(1), Menu(M_PLAY);
}
static void Ini(const char *path, const char *text)
{
    FILE *f;
    WritePrivateProfileStringA(NULL, NULL, NULL, path);
    DeleteFileA(path);
    if (text && !fopen_s(&f, path, "wb")) fputs(text, f), fclose(f);
}
static void Start(const char *own, const char *pe, int created)  // pe: a text, "" = the user's copy (test\data), NULL = no file
{
    WIN32_FILE_ATTRIBUTE_DATA a, b;
    Ini(g_iniPath, own);
    if (pe && !*pe) CopyFileA("data\\hud_pe_mixed.ini", g_peIni, FALSE); else Ini(g_peIni, pe);
    memset(&a, 0, sizeof a), memset(&b, 0, sizeof b);
    GetFileAttributesExA(g_peIni, GetFileExInfoStandard, &a);
    g_iniCreated = created, g_iniFallback = 0, g_hstRead = 0, g_hstHidUnsaved = 0;
    memset(g_hstUnsaved, 0, sizeof g_hstUnsaved);
    HudSetInit();
    HudInit();
    GetFileAttributesExA(g_peIni, GetFileExInfoStandard, &b);
    CHECK(!memcmp(&a.ftLastWriteTime, &b.ftLastWriteTime, sizeof a.ftLastWriteTime) && a.nFileSizeLow == b.nFileSizeLow, "her ini is not written");
}
static int RowsB(const BYTE *w) { int r; for (r = 0; r < HUDR_N; ++r) if (HudRowGet(r) != w[r]) return 0; return 1; }
static int Rows(const int *w) { int r; for (r = 0; r < HUDR_N; ++r) if (HudRowGet(r) != w[r]) { printf("  row %d is %s\n", r, HudRowWord(r, HudRowGet(r))); return 0; } return 1; }
// v4.7.0 HDBAR: HUD Style Stock with Health Bar HD: our bar in the gauge's place, the gauge hidden by its own word for this call; every doubt: the gauge
static void Gauge(float val, float delta, int state) { *(float *)0x108DA90 = 100.0f, *(float *)0x108DA94 = val, *(float *)0x108DA9C = delta, *(int *)0x108DAA0 = state, *(int *)0x108DAC8 = 2, *(int *)0x108DC60 = 0; }
static void Extent(float o[4]) { int i; o[0] = o[1] = 1e9f, o[2] = o[3] = -1e9f; for (i = 0; i < g_got.n; ++i) { const HstVtx *v = &g_hudV[i]; if (v->x < o[0]) o[0] = v->x; if (v->x > o[2]) o[2] = v->x; if (v->y < o[1]) o[1] = v->y; if (v->y > o[3]) o[3] = v->y; } }
static void TestStockHd(void)
{
    float o[4];
    int d, n;
    Pe(HUDP_NONE), Fresh(0), g_hst[HUDR_BAR] = 0, Gauge(80.0f, 0.0f, 0), d = g_draws;
    CHECK(Frame() && g_draws == d + 1 && g_gauge == 0 && g_belt == 1 && g_seen == 0, "Stock HD: one drawing, the gauge hidden, the belt drawn");
    Extent(o);
    CHECK(o[0] > 301.0f && o[0] < 330.0f && o[2] < 302.0f + 200.0f * 2.8125f && o[1] > 53.0f && o[3] < 53.0f + 48.0f * 2.411f, "in the gauge's picture (%.1f %.1f %.1f %.1f)", o[0], o[1], o[2], o[3]);
    CHECK(!(SH4R_Hud.owns & HUDB_PLUS), "the plus is not ours, as before");
    n = g_got.n, Gauge(60.0f, 20.0f, 1), Frame(); CHECK(g_got.n > n, "a hit: the piece that goes (%d, %d)", n, g_got.n);
    *(float *)0x653B8C = 0.0f, d = g_draws, Frame(); CHECK(g_gauge == 0 && g_got.n == 0, "faded out by the game (Auto Hide): nothing of either");
    *(float *)0x653B8C = 0.7f, g_hst[HUDR_SFX] = 1, *(float *)0x108DC68 = 60.0f, *(float *)(0x10A0F20 + 0x21C) = 60.0f;
    for (d = 0; d < 6; ++d) Sleep(8), Frame();
    CHECK(g_gauge == 0 && g_stb.st.charge > 0.3f && g_got.n > n + 100, "a charge: the frame glows (%.2f, %d vertices)", g_stb.st.charge, g_got.n);
    HUD_VISIBLE = 0; d = g_draws, Frame(); CHECK(g_draws == d && g_gauge == 0, "the game shows no gauge: neither do we"); HUD_VISIBLE = 1;
    HUD_STORY = 0, d = g_draws, Frame(); CHECK(g_draws == d, "before the story shows it: nothing"); HUD_STORY = 4;
    g_drawOk = 0, Frame(); CHECK(g_gauge == 1, "our drawing failed: the gauge in the same frame"); g_drawOk = 1;
    g_back = 0, Frame(); CHECK(g_gauge == 1, "another target: the gauge"); g_back = 1;
    *(float *)0x108DA90 = 0.0f, Frame(); CHECK(g_gauge == 1, "no gauge set up yet: the game's way"); *(float *)0x108DA90 = 100.0f;
    g_hst[HUDR_BAR] = 1, Frame(); CHECK(g_gauge == 1, "Original: the game draws, untouched"); g_hst[HUDR_BAR] = 0;
    g_hst[HUDR_STYLE] = 1, Frame(); CHECK(g_ourPlus && g_gauge == 0 && g_gotLook.style == 1 && g_stb.st.started, "Glass: the plus"); g_hst[HUDR_STYLE] = 0;
    g_fault = 2, Frame(); CHECK(g_gauge == 1 && g_hudOff, "a fault: off, the gauge is back"); g_fault = 0;
    Pe(HUDP_OLD), Fresh(0), g_hst[HUDR_BAR] = 0, d = g_draws, Frame();
    CHECK(PrwOwnPlus() ? g_draws == d && !g_hudSilent : g_gauge == 0, "Playable Eileen with a plus of her own: nothing of ours");
    Pe(HUDP_NONE), Fresh(0), g_hst[HUDR_SFX] = 0;
    // the samples: the same drawing on the three pages, the old picture with Original
    g_hst[HUDR_BAR] = 0; CHECK(SampleN(LP_HUD, 0) > 300 && !Users() && SampleN(LP_HUDCOL, 3) > 300 && SampleN(LP_HDPICS, 0) > 300 && !Users(), "the sample is the HD bar, without the game's picture");
    g_hst[HUDR_STYLE] = 1; CHECK(SampleN(LP_HDPICS, 0) < 0, "HD Pictures with a HUD Style: no sample"); g_hst[HUDR_STYLE] = 0, g_hst[HUDR_BAR] = 1;
}
static void TestImport(void)
{
    static const int kUser[HUDR_N] = { 4, 3, 5, 5, 2, 0, 0, 2, 1, 1, 6, 7, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0 }, kOther[HUDR_N] = { 2, 3, 0, 1, 3, 5, 1, 0, 1, 0, 8, 7, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0 },
                     kFresh[HUDR_N] = { 4, 3, 5, 5, 2, 0, 0, 2, 1, 1, 6, 7, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0 };  // v4.7.0 HDBAR: Charge Effect is Off where an ini was there before
    unsigned char kNewOnOld[HUDR_N];  // v3.91 LOOK: + the cursors (FF8000 is Own), HUD Look Own
    static const char *const kOwnRows = "[HUD]\nStyle=Grunge\nColour=Cyan\nOutline=Cyan\nChargeRingColour=Cyan\n";
    const HudHidden *h;
    char b[64];
    Start("[Gameplay]\nX=1\n", "", 0);
    h = HudHiddenNow();
    CHECK(Rows(kUser), "the mixed set of a real player: Flat, Red / Silver / Silver ...");
    CHECK(h->x == 24 && h->y == 24 && fabsf(h->bright - 0.7f) < 0.001f && h->weaponRgb == 0xFFFFFF && h->itemRgb == 0x3C8CFF && h->curseX == 452 && h->curseY == 42 && h->curseSize == 1.0f && h->pulse, "its hidden keys");
    CHECK(h->keysFound, "imported once");
    GetPrivateProfileStringA("HUD", "Style", "", b, sizeof b, g_iniPath);
    CHECK(!strcmp(b, "Flat"), "written: %s", b);
    CHECK(strstr(g_last, "Playable Eileen") != NULL, "the line: %s", g_last);
    HudSetIniReread(), Ini(g_peIni, "[HUD]\nStyle=Glass\n"), HudInit();
    CHECK(Rows(kUser), "never a second time");
    Pe(HUDP_OFF), Fresh(4), Frame();
    CHECK(g_ourPlus && g_gotLook.style == 4, "Henry has it at once");
    Pe(HUDP_NONE);
    Start(NULL, "[HUD]\n; Style  a comment\nStyle=grunge ; x\nX=30\nY=9999\nScale=1.3\nOpacity=52\nRingShow=charging\nRegenDrip=0\nPoiHand=0\nWeaponColor=80FF8000\nItemColor=zz\n[HudTheme]\nHealth=Nurse\nChain=Ghost\n[Curse]\nMeterSize=150\n", 0);
    h = HudHiddenNow();
    // ("grunge ; x": an ini value with a comment behind it is read as she reads it, up to the ';')
    CHECK(HudRowGet(HUDR_COLOUR) == 3 && HudRowGet(HUDR_LINE) == 0 && HudRowGet(HUDR_RING) == 1 && HudRowGet(HUDR_SIZE) == 3 && HudRowGet(HUDR_OPAC) == 5 && HudRowGet(HUDR_CHARGE) == 1 && !HudRowGet(HUDR_REGEN) && !HudRowGet(HUDR_EYE), "old names and steps");
    CHECK(h->x == 30 && h->y <= 448.0f && h->weaponRgb == 0xFF8000 && h->itemRgb == 0x3C8CFF && h->curseSize == 1.5f, "hidden: %.0f %.0f %06X %06X %.2f", h->x, h->y, h->weaponRgb, h->itemRgb, h->curseSize);
    CHECK(Rows(kOther), "the whole set");
    Start("[Gameplay]\nX=1\n", NULL, 0);
    CHECK(RowsB(kHudSetOld), "no Playable Eileen, an old install: Stock, Stock, Eye");
    GetPrivateProfileStringA("HUD", "Style", "", b, sizeof b, g_iniPath);
    CHECK(!strcmp(b, "Stock"), "... written: %s", b);
    Start("[Gameplay]\nX=1\n", "\x01\xFF[[[HUD\n=\nStyle\n[Curse\n", 0);
    CHECK((memcpy(kNewOnOld, kHudSetNew, sizeof kNewOnOld), kNewOnOld[HUDR_SFX] = 0, RowsB(kNewOnOld)), "a broken file of hers: as one without a HUD Style");  // v3.114.0 RING
    Start("[Gameplay]\nX=1\n", "[PlayableEileen]\nEnabled=1\n[Curse]\nMeter=Always\n", 0);
    CHECK((memcpy(kNewOnOld, kHudSetNew, sizeof kNewOnOld), kNewOnOld[HUDR_SFX] = 0, RowsB(kNewOnOld)), "Playable Eileen v1.58.0 and later, a file without a HUD of her own: a new install's rows");
    GetPrivateProfileStringA("HUD", "Style", "", b, sizeof b, g_iniPath);
    CHECK(!strcmp(b, "Glass"), "... written: %s", b);
    Start("[Gameplay]\nX=1\n", "[HUD]\nStyle=Purple\nScale=abc\nOpacity=\nX=nan\n", 0);
    CHECK(HudRowGet(HUDR_STYLE) == 1 && HudRowGet(HUDR_SIZE) == 2 && !HudRowGet(HUDR_OPAC) && HudHiddenNow()->x == 24, "nonsense values: her defaults");
    Start("[Gameplay]\nX=1\n", "[HUD]\nStyle=Original\n", 0);
    CHECK(HudRowGet(HUDR_STYLE) == 0 && HudRowGet(HUDR_BELT) == 1, "her Original is Stock, her belt colours stay");
    Start(kOwnRows, "", 0);
    CHECK(HudRowGet(HUDR_STYLE) == 2 && HudRowGet(HUDR_COLOUR) == 1, "keys of our own: nothing is taken over");
    Start("[HUD]\nStyle=Glass\nColour=Pink\nOutline=Pink\nChargeRingColour=Pink\nSize=100\nOpacity=100\n", NULL, 1);
    CHECK(HudRowGet(HUDR_STYLE) == 1, "a new install keeps the new defaults");
    Start("[HUD]\nStyle=Glass\nColour=Pink\n", "", 1);
    CHECK(Rows(kFresh), "a new install beside a set-up Playable Eileen takes her HUD");
    g_iniFallback = 1, Ini(g_iniPath, "[Gameplay]\nX=1\n"), HudInit(), GetPrivateProfileStringA("HUD", "Style", "none", b, sizeof b, g_iniPath);
    CHECK(!strcmp(b, "none"), "an ini that cannot be written is left alone");
    g_iniFallback = 0;
}

// ---------------------------------------------------------------- the pictures
static unsigned char *g_pic;                    // 1280 x 360, B G R A
static RTex g_tex[HSS_N];
static void Tile(FILE *o, const char *sheet, const char *label, int row, int col, int x0, int y0, int w, int h, int step)  // every step-th pixel
{
    RImg im;
    char s[24] = { 0 }, t[40] = { 0 };
    int x, y, k[4];
    im.w = w * step, im.h = h * step, im.p = (float *)malloc((size_t)im.w * im.h * 12);
    for (y = 0; y < im.h; ++y)
        for (x = 0; x < im.w; ++x) {
            const int sx = (int)((float)(x + x0) * 1280.0f / g_w), sy = (int)((float)(y + y0) * 360.0f / g_h);
            const unsigned char *q = g_pic + ((sy < 359 ? sy : 359) * 1280 + (sx < 1279 ? sx : 1279)) * 4;
            float *d = im.p + (y * im.w + x) * 3, r = q[2] / 255.0f, g = q[1] / 255.0f, b = q[0] / 255.0f, m = (r + g + b) / 3.0f;
            switch (g_gotLook.vision) {          // a rough stand-in for the filter (test\hudplus_dump.c's)
            case HBT_THERMAL: r = 0.35f * m, g = 0.45f * m, b = 0.20f + 1.3f * m; break;
            case HBT_SPIRIT: r = 0.75f * m, g = 0.95f * m, b = 1.15f * m; break;
            case HBT_NV: r = 0.54f * m, g = 1.8f * m, b = 0.72f * m; break;
            case HBT_MONO: r = g = b = 1.8f * m; break;
            }
            d[0] = HplSat(r), d[1] = HplSat(g), d[2] = HplSat(b);
        }
    RDraw(&im, &g_got, &g_tex[g_gotLook.style], g_gotLook.grey, x0, y0);
    strncpy_s(s, 24, sheet, 23), strncpy_s(t, 40, label, 39), k[0] = row, k[1] = col, k[2] = w, k[3] = h;
    fwrite(s, 24, 1, o), fwrite(t, 40, 1, o), fwrite(k, 16, 1, o);
    for (y = 0; y < h; ++y) for (x = 0; x < w * 3; ++x) {
        float a = 0.0f;
        int i, j;
        for (j = 0; j < step; ++j) for (i = 0; i < step; ++i) a += im.p[((y * step + j) * im.w + (x / 3) * step + i) * 3 + x % 3];
        fputc((int)(a / (float)(step * step) * 255.0f + 0.5f), o);
    }
    free(im.p);
}
static void Play(float w, float h, float hp, float charge, int vision, int ms)
{
    const DWORD t = GetTickCount();
    g_w = w, g_h = h;
    Fresh(4), g_vision = vision;
    g_hst[HUDR_COLOUR] = 3, g_hst[HUDR_LINE] = g_hst[HUDR_RING] = 5;
    *(float *)(0x10A0F20 + 8) = hp, *(float *)0x108DC68 = charge, *(float *)(0x10A0F20 + 0x21C) = charge;
    do Sleep(8), Frame(); while (GetTickCount() - t < (DWORD)ms);
}
static int Sheet(const char *out, const char *dds)
{
    static const struct { const char *n; float hp, ch; int pe, vis; } kT[] = { { "Henry, 100 %", 100, 0, 0, 0 }, { "low health, 15 %", 15, 0, 0, 0 }, { "full charge", 70, 100, 0, 0 },
        { "cursed (new PE On): plus", 60, 0, 3, 0 }, { "Thermal", 60, 60, 0, HBT_THERMAL }, { "Spirit", 60, 60, 0, HBT_SPIRIT }, { "Night Vision", 60, 60, 0, HBT_NV }, { "Night Mono", 60, 60, 0, HBT_MONO } };
    FILE *f, *o;
    int i;
    if (fopen_s(&f, dds, "rb") || fopen_s(&o, out, "wb")) return 1;
    g_pic = (unsigned char *)calloc(1280 * 360, 4), fseek(f, 128, SEEK_SET), fread(g_pic, 4, 1280 * 360, f), fclose(f);
    RAtlas(&g_tex[4], 4);
    g_curse.meter = 78.0f;
    for (i = 0; i < 8; ++i) {
        Pe(kT[i].pe), Play(1920, 1080, kT[i].hp, kT[i].ch, kT[i].vis, i == 2 ? 900 : 700);
        Tile(o, "sheet", kT[i].n, i / 4, i % 4, 262, 30, 330, 250, 1);
        if (i == 3) Tile(o, "sheet", "... and her curse ring", 2, 0, 1380, 20, 330, 250, 1);
    }
    Pe(0);
    Play(640, 480, 60, 60, 0, 700), Tile(o, "sheet", "640 x 480, x 0.5", 2, 1, 0, 0, 320, 240, 2);
    Tile(o, "sheet", "640 x 480, 1:1", 2, 2, 0, 0, 330, 250, 1);
    Fresh(4), g_lpage = LP_HUD, g_w = 1920, g_h = 1080;
    for (i = 0; i < 40; ++i) Sleep(10), ++g_fxFrame, HudSampleDraw();
    Tile(o, "sheet", "the sample on the HUD page (1080)", 2, 3, 860, 400, 330, 250, 1);
    g_hudW = HW_43, Play(5120, 1440, 60, 60, 0, 500), Tile(o, "wide", "5120 x 1440, HUD Width 4:3, x 0.25", 0, 0, 0, 0, 1280, 360, 4);
    g_hudW = HW_FULL, Play(5120, 1440, 60, 60, 0, 500), Tile(o, "wide", "5120 x 1440, HUD Width full, x 0.25", 1, 0, 0, 0, 1280, 360, 4);
    Pe(3), Play(5120, 1440, 60, 60, 0, 700), Tile(o, "wide", "5120 x 1440, full, new PE On, x 0.25", 2, 0, 0, 0, 1280, 360, 4);
    fclose(o);
    return 0;
}
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    printf("FAIL: crashed, %08lX at %p (g_game %p, this %p)\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (void *)g_game, (void *)Crash);
    return EXCEPTION_EXECUTE_HANDLER;
}
int main(int argc, char **argv)
{
    SetUnhandledExceptionFilter(Crash), setvbuf(stdout, NULL, _IONBF, 0);
    if ((DWORD)(DWORD_PTR)g_game > 0x650000 || (DWORD)(DWORD_PTR)g_game + sizeof g_game < 0x1400000) { printf("FAIL: the game's memory is not covered (%p)\n", (void *)g_game); return 1; }
    GetFullPathNameA("out\\hud_test.ini", sizeof g_iniPath, g_iniPath, NULL), GetFullPathNameA("out\\hud_test_pe.ini", sizeof g_peIni, g_peIni, NULL);
    { int r; HudHidden h; for (r = 0; r < HUDR_N; ++r) g_hst[r] = kHudSetNew[r]; HudHidDefault(&h), HstHidPublish(&h); }
    if (argc > 3 && !strcmp(argv[1], "sheet")) return Sheet(argv[2], argv[3]);
    TestTable(), TestHers(); TestWord(), TestValues(), TestMenu(), TestStockHd(), TestImport();
    CHECK(SH4R_Hud.magic == 'RHUD' && SH4R_Hud.version == 2 && SH4R_Hud.size == 40 && (BYTE *)&SH4R_Hud.owns - (BYTE *)&SH4R_Hud == 16 && (BYTE *)&SH4R_Hud.frame - (BYTE *)&SH4R_Hud == 32, "the export: %lu bytes", SH4R_Hud.size);
    DeleteFileA(g_iniPath), DeleteFileA(g_peIni);
    printf("hud_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
