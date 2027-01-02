// v3.86 M1: native test of src\menu.inc, the floating menu's host (test\build_menu_host_test.cmd): the real file runs against a small stand-in for the
// game that lies at the game's own addresses. This exe is linked at 0x400000 with a 16 MB block behind its code, so 0x4F8DD0 .. 0x1236C60 are its own
// memory; the overlay's functions there are jumps to the fakes below, which do what the exe's do (sub-mode words, phase, photo, sound, HUD byte).
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN  // (else rpcndr.h makes "small" a macro: hudplus_sim.h)
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1020000];
#pragma bss_seg()
#define M(a) (*(volatile int *)(a))
static int bad, n, g_front = 1, g_drawOk = 1, g_draws, g_keyVk[256], g_iniW, g_leaves, g_live, g_liveLeft, g_repair, g_mcTicks, g_mcOpenTicks, g_boom, g_anom, g_bridge, g_deny, g_refuse;
static unsigned g_now = 100000; static char g_lastLog[400], g_iniKey[64];
#define T(c) do { ++n; if (!(c)) { ++bad; printf("FAIL line %d: %s   (sub %d req %d phase %d photo %d, last log: %s)\n", __LINE__, #c, M(0x107BF54), M(0x107BF58), M(0xFD5C20), M(0x12E3E2C), g_lastLog); } } while (0)
static int g_photoSaid;  // v3.87 M2B: log lines that say why the photo stands in for the living picture
static void Log(const char *f, ...) { va_list a; va_start(a, f); _vsnprintf_s(g_lastLog, sizeof g_lastLog, _TRUNCATE, f, a); va_end(a); if (strstr(g_lastLog, "the photo instead of")) ++g_photoSaid; }
#define LogV Log
#define LogT Log
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anom; va_start(a, f); _vsnprintf_s(g_lastLog, sizeof g_lastLog, _TRUNCATE, f, a); va_end(a); }
static SHORT FakeKey(int vk) { return g_keyVk[vk & 255] ? (SHORT)0x8000 : 0; }
static DWORD FakeTick(void) { return g_now; }
static BOOL FakeIni(const char *s, const char *k, const char *v, const char *p) { (void)s, (void)v, (void)p; ++g_iniW; strcpy(g_iniKey, k); return 1; }
#define GetAsyncKeyState FakeKey
#define GetTickCount FakeTick
#undef WritePrivateProfileStringA
#define WritePrivateProfileStringA FakeIni
static HRESULT __stdcall Coop(void *d) { (void)d; return 0; }
static void *g_vt[8] = { 0, 0, 0, (void *)Coop }, *g_devObj[1] = { g_vt }, *g_devP = g_devObj;
#define DEV g_devP
#define VT(d, i) ((*(void ***)(d))[i])
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((void *)(ULONG_PTR)s->va, s->stock, s->len); }
static HMODULE g_exe = (HMODULE)0x400000; static char g_iniPath[8]; static int g_iniFallback, g_qsLoading, g_qsReq, g_qsTickOn = 1, g_omReady = 1, g_qsSaveVk = VK_F5, g_qsLoadVk = VK_F9, g_fxKeyVk, g_skVk, g_padFam = 1;
static long g_omCapX, g_omCapY; static int g_enabled = 1;
static int IniInt(const char *s, const char *k) { (void)s; return !strcmp(k, "Enabled") ? g_enabled : !strcmp(k, "PadHold") ? 1 : !strcmp(k, "Size") ? 100 : !strcmp(k, "PosX") ? 1000 : !strcmp(k, "PosY") ? 500 : 0; }
static const char *g_iniX, *g_iniY;  // v3.102.0 STICK: what the file holds for PosX / PosY (NULL = the defaults)
static void IniStr(const char *s, const char *k, char *o, DWORD c) { (void)s; strcpy_s(o, c, !strcmp(k, "PosX") ? (g_iniX ? g_iniX : "1000") : !strcmp(k, "PosY") ? (g_iniY ? g_iniY : "500") : "F8"); }
// v3.102.0 STICK: the game's joystick: GetDeviceState (slot 9) gives lRx / lRy; the step's clock follows the test's
#include "../src/omni_sim.h"
static long g_rx, g_ry; static int g_padFails;
static HRESULT __stdcall PadState(void *d, DWORD n, void *p) { (void)d, (void)n; if (g_padFails) return E_FAIL; ((LONG *)p)[3] = g_rx, ((LONG *)p)[4] = g_ry; return 0; }
static void *g_padVt[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, (void *)PadState }, *g_padObj[1] = { g_padVt };
static BOOL FakeQpc(LARGE_INTEGER *t) { t->QuadPart = g_now; return 1; }
static BOOL FakeQpf(LARGE_INTEGER *t) { t->QuadPart = 1000; return 1; }
#define QueryPerformanceCounter FakeQpc
#define QueryPerformanceFrequency FakeQpf
static int QsKey(const char *s, int d) { return s[0] == 'F' ? VK_F1 + atoi(s + 1) - 1 : d; }
static int InFront(void) { return g_front; }
static const char *QsGuardPassing(void) { return M(0x137F98C) ? "fading" : NULL; }
static const char *SkNotLive(void) { return M(0xFD5C20) || M(0x107BF54) ? "menu" : NULL; }
static void Encode(BYTE *o, size_t c, const char *s) { strcpy_s((char *)o, c, s); }
#ifndef MH_OWN_WDWORD
static const char *WdWord(const char *s) { return s; }  // v3.95.0 LOAD: words.inc (English)
static const char *WdHstWord(const char *s) { return s; }  // v4.2.0 CYR
#endif
static float g_w = 1280, g_h = 720; static float FxW(void) { return g_w; } static float FxH(void) { return g_h; }  // v3.88 P: other pictures too
static int FxOnBackBuffer(void *d) { (void)d; return 1; }
enum { PADFAM_GENERIC, PADFAM_XBOX, PADFAM_PS, PADFAM_NINTENDO, PADFAM_N };
static const char *const kPadBtn[PADFAM_N][12] = { { "0", "1", "2", "3", "4", "5" }, { "A", "B", "X", "Y", "LB", "RB" }, { "Cross" }, { "B" } };
static DWORD MfCbAddr(void);
static int EmBridgeOpen(void) { return g_bridge; }
static int EmOverlay(DWORD cb) { M(0x107BF54) = 1, M(0x107BF58) = 1, M(0x107BF5C) = (int)cb; return 1; }  // (inside the hand-over overlay)
#include "../src/menu_fwd.h"
#include "../src/hbtheme_sim.h"
// the shared look's real pure half (hudstyle.inc's device part is counted), the real HUD settings' rules, the real plus of the HUD page's sample
#include "../src/hudstyle_sim.h"
static int g_hstEnable = 1, g_hstOff;
static int g_wants; static void HstWant(int user, int on, int style) { (void)user, (void)on, (void)style; ++g_wants; }  // v3.115.0 X2: counted
static int g_cells, g_baked, g_vis;  // v3.90 HUD: the sheet is there, whose it still is (0 = the style asked for), the filter's look
static int HstCells(void *dev, HstPick *p) { (void)dev; if (g_baked) p->style = g_baked; return g_cells; }
static HstFont g_fontNow; static const HstFont *HstFontNow(void) { return &g_fontNow; }
static int HstVisionNow(float *fsK) { if (fsK) *fsK = 1.0f; return g_vis; }
#include "../src/hudset_sim.h"
static int g_hudV[HUDR_N] = { 1, 0, 0, 0, 2, 0, 0, 1, 1, 1, 6, 7, 0 };
static int HudRowGet(int r) { return g_hudV[r]; }
static const HudHidden *HudHiddenNow(void) { static HudHidden h; HudHidDefault(&h); return &h; }
#include "../src/hudplus_sim.h"
static int HudRowUi(int r) { const int t = HudSetTwin(r); return t >= 0 && g_hudV[HUDR_STYLE] <= 0 ? t : r; }  // (hudset.inc)
#include "../src/stockbar.inc"  // v4.7.0 HDBAR: the HD bar of the samples (menupv.inc PvwHd)
#include "../src/menu_sim.h"
// ---- the other units, counted
#ifdef MENU_HOST_REAL_LIVE   // v3.87 MERGE2A (build_menu_live_host_test.cmd): the real menulive.inc under the real menu.inc: the two units meet here only
typedef struct { float dist, side; int on; } CamCfg; enum { CAMF_SIDE = 16, CAMF_BOOM = 32 }; static int g_camHeld; static float g_camMat[16]; static void CamHeldLog(int h) { (void)h; } static CamCfg g_cam; static int g_camHooked = 1, g_camFault, g_dofOn = 1, g_spInstalled = 1, g_initFaulted, g_thGridHook, g_fogGridOn = -1;
static const float *g_camLastM; static float g_camLastFov; static int g_steps, g_worldN, g_faultStep, g_who;
static int LogQuota(volatile LONG *q, LONG m) { return InterlockedIncrement(q) <= m; }
static void CamFovC(float f) { (void)f; } static void SmoothRestore(void) {}
static void __cdecl PhaseDrawBegin(void) { g_who = 1; } static void __cdecl PhaseDrawEnd(void) { g_who = 2; } static void __cdecl FiPhaseDraw(void) { g_who = 3; } static void __cdecl hkThGrid(void) { g_who = 4; } static void __cdecl hkFogGrid(void) { g_who = 5; }
static void LiveStep(DWORD a) { (void)a; ++g_steps; if (M(0xFD5C20) != 0) ++bad, printf("FAIL: a draw step saw phase %d\n", M(0xFD5C20)); if (g_faultStep && !--g_faultStep) RaiseException(0xE0000003, 0, 0, NULL); }
static int g_pokes;
static int LivePoke(DWORD a, const DWORD *v) { ++g_pokes; *(DWORD *)(ULONG_PTR)a = *v; return 1; }
#define ML_VA(a) ((ULONG_PTR)(a))
#define ML_RUN0(a) LiveStep(a)
#define ML_RUN1(a, x) ((void(__cdecl *)(int))(ULONG_PTR)(a))(x)
#define ML_POKE(a, p) LivePoke((a), (p))
#define MfLiveEnter RealLiveEnter
#define MfLiveLeave RealLiveLeave
#define MfLiveDrop RealLiveDrop
static void RealLiveDrop(void);
static int RealLiveEnter(void); static void RealLiveLeave(void);
#include "../src/menulive.inc"
#undef MfLiveEnter
#undef MfLiveLeave
#undef MfLiveDrop
static void MfLiveDrop(void) { RealLiveDrop(); if (g_live > g_liveLeft) ++g_liveLeft; }
static int g_photoOnly;  // the living picture refused (LivePicture=0 or a fault before)
static int MfLiveEnter(void) { const int r = RealLiveEnter(); ++g_live; if (!r != g_photoOnly) ++bad, printf("FAIL: MfLiveEnter gave %d, wanted %d (last log: %s)\n", r, !g_photoOnly, g_lastLog); return r; }
static void MfLiveLeave(void) { RealLiveLeave(); if (g_live > g_liveLeft) { ++g_liveLeft; if (g_boom == 2) { g_boom = 0; RaiseException(0xE0000002, 0, 0, NULL); } } }
static void LiveSetup(void)
{
    int k; DWORD *const play = (DWORD *)0x62BC78, *const paused = (DWORD *)0x62BCF0;
    for (k = 0; k < 16; ++k) play[k] = kMlPlay[k].va;
    play[ML_I_WORLD] = (DWORD)(ULONG_PTR)PhaseDrawBegin, play[ML_I_ACTORS] = (DWORD)(ULONG_PTR)FiPhaseDraw, play[ML_I_ICON] = (DWORD)(ULONG_PTR)PhaseDrawEnd;  // (as Refined leaves the list)
    for (k = 0; k < 4; ++k) paused[k] = kMlPaused[k];
    *(DWORD *)0x62BD08 = 0x62BCF0, memcpy((void *)0x55A160, kMlDrop, sizeof kMlDrop);
}
// v3.87 M2B: what hud.inc's HudFrame finds between MfOverlaysIn and MfOverlaysOut in every frame of an open menu (test\hud_test.c plays these words)
static int g_seamAsk, g_seamPhoto, g_seamLive;
static void Seam(void)
{
    const int raw = M(0xFD5C20), hud = *(BYTE *)0x1079C30, photo = M(0x12E3E2C); int ok = 1;
    if (!MfOpen()) return;
    if (raw == 0 && MfLive()) ++g_seamLive, ok = !hud && MfStands() && MfPhase() == 2 && photo != 1 && photo != 2;
    else if (raw == 0) ++g_seamAsk, ok = !hud && photo == 1 && !MfStands();
    else ++g_seamPhoto, ok = raw == 2 && MfPhase() == 2;
    if (!ok) ++bad, printf("FAIL: the seam to hud.inc: phase %d, HUD %d, photo %d, live %d, stands %d, true phase %d\n", raw, hud, photo, MfLive(), MfStands(), MfPhase());
}
static void LiveFrame(void)  // the draw half: the paused list, then the overlays' window; afterwards every word is the game's again
{
    const int ph = M(0xFD5C20), su = M(0x107BF54), wo = M(0xFD5C34);
    if (ph == 2) { const DWORD *l = (const DWORD *)(ULONG_PTR)M(0x62BD08); int was = g_steps; for (; *l; ++l) if (*l == (DWORD)(ULONG_PTR)MfLivingStep) MfLivingStep(); g_worldN += g_steps - was == ML_NDRAW; }
    MfOverlaysIn(); Seam(); MfGlowIn(); MfGlowOut(); MfOverlaysOut();
    if (M(0xFD5C20) != ph || M(0x107BF54) != su || M(0xFD5C34) != wo) ++bad, printf("FAIL: a word was not put back (phase %d, was %d)\n", M(0xFD5C20), ph);
}
static int LiveClean(void) { return M(0x62BD08) == 0x62BCF0 && (g_mfL.state == ML_OUT || g_mfL.state == ML_LAST) && !MfLive() && !MfStands() && !MfKeepRate(); }
#else
static int MfLiveWhyNot(void) { return 0; } static int MfLiveEnter(void) { ++g_live; M(0x12E3E2C) = 3; return 1; } static void MfLiveLeave(void) { if (g_live > g_liveLeft) { ++g_liveLeft; if (g_boom == 2) { g_boom = 0; RaiseException(0xE0000002, 0, 0, NULL); } } }
static void MfLiveDrop(void) { if (g_live > g_liveLeft) ++g_liveLeft, M(0x12E3E2C) = 2; } static int MfKeepRate(void) { return 0; } static void MfRepair(void) { ++g_repair; }
static void LiveSetup(void) {} static void LiveFrame(void) {} static int LiveClean(void) { return 1; }
#endif
static void McTick(void) { ++g_mcTicks; if (MfOpen()) ++g_mcOpenTicks; } static void McQueueTick(void) {}
static int g_mcaTicks; static void McaTick(void) { ++g_mcaTicks; }  // v3.91 CHA
static float g_val[4]; static int g_saves, g_acts;
static float VGet(int a) { return g_val[a]; } static void VSet(int a, float v, int s) { g_val[a] = v, g_saves += s; }
static const MfRow kR[4] = { { "Dial", "h", 0, MF_DIAL, 0, 0, 0, 300, 10, 50, 100, "%", VGet, VSet, NULL, 0 }, { "Bar", "h", 0, MF_BAR, 0, 0, 1, 100, 1, 10, 0, NULL, VGet, VSet, NULL, 1 },
                             { "Go", "h", 0, MF_ACTION, 1, MFR_QUEUED, 0, 0, 0, 0, -1, NULL, NULL, NULL, NULL, 2 }, { "Switch", "h", 0, MF_SWITCH, 0, 0, 0, 1, 1, 1, 0, NULL, VGet, VSet, NULL, 3 } };
static int g_pvRows; static const MfRow *PvRow(int i);  // v3.88 P
static void (*g_extraTick)(void); static int g_prwTicks, g_rowsMoved; static int g_prwOn; static int PrwOn(void) { return g_prwOn; } static void PrwTick(void) { ++g_prwTicks; } static int MfRowsMoved(int p) { (void)p; return g_rowsMoved; } static void MfRowsFresh(void) {} static const char *MfRowNote(const MfRow *r) { (void)r; return NULL; }  // v3.97.0 ROWS
static void MfRowsInit(void) {} static const MfRow *MfRowAt(int p, int i) { if (g_pvRows) return PvRow(i); (void)p; if (g_boom == 1) { g_boom = 0; RaiseException(0xE0000001, 0, 0, NULL); } return &kR[i]; }
static int MfRowsWait(void) { return 0; } static void MfRowsTick(void) { } static int MfRowCount(int p) { (void)p; return g_pvRows == 3 ? 8 : g_pvRows == 1 ? 5 /* menupv_host.h PR_N */ : 4; } static void MfPageBuild(int p) { (void)p; } static int g_preReads; static void MrPresetRead(void) { ++g_preReads; } static int MrIdxOf(int a) { return a & 0xFFFF; } static void McDenied(int a, int i, const char *w) { (void)a; (void)i; (void)w; } static int MfRowAct(const MfRow *r) { (void)r; ++g_acts; MfCloseSoon(); return 1; }
static int g_lastN, g_peakN, g_lostN;
static void PvSee(const HstBatch *b);  // v3.88 P
static HstVtx g_shot[MF_VTX]; static HstSeg g_shotSeg[HST_SEG_MAX]; static int g_shotN, g_shotSegN, g_shotStyle;  // v3.90 HUD: the last frame
static int FakeDraw(void *d, HstBatch *b, const HstLook *l) { (void)d; g_shotN = b->n, g_shotSegN = b->nseg, g_shotStyle = l->style, memcpy(g_shot, b->v, b->n * sizeof *b->v), memcpy(g_shotSeg, b->seg, b->nseg * sizeof *b->seg); PvSee(b); g_lastN = b->n; if (b->n > g_peakN) g_peakN = b->n; g_lostN += b->lost; if (g_drawOk) ++g_draws; return g_drawOk; }
#define HstDraw FakeDraw
#include "menupv_host.h"  // v3.88 P: the samples of the chosen row: rows, values, what a frame drew
static DWORD DcAskFrameAddr(void);  // v3.91.2 MTEXT
// v3.92 PASB: no file "playas.dat" here: 13 tabs (the page has its own test, playas_page_test.c)
static int PaThere(void) { return 0; }  static int MfRowsHers(int p) { return p == MFP_EILEEN || p == MFP_SETTINGS || p == MFP_HUD || p == MFP_HENRY; }  static int MfRowRing(const MfRow *r, int *c) { (void)r; (void)c; return 0; }  // v3.113.0 BUNDLE
static unsigned PaPIdOf(const MfRow *r) { (void)r; return 0; }
static int MrPaRow(unsigned id) { (void)id; return 0; }
static int PaPStale(void) { return 0; }
static void PaPDenied(const MfRow *r) { (void)r; }
#include "../src/menu.inc"

#define PVH_PART2
#include "menupv_host.h"
// ---------------------------------------------------------------- the stand-in for the game
static int __cdecl G_May(void) { if (g_refuse || !M(0x107BF50) || M(0x107BF54) || M(0x107BF58)) return 0; M(0x107BF54) = -1, M(0x107BF58) = 1, M(0x107BF5C) = 0; *(BYTE *)0x1079C30 = 0; M(0x108000C) = 2; return 1; }
static int __cdecl G_Cb(int f) { if (!M(0x107BF54) || g_deny) return 0; M(0x107BF5C) = f; return 1; }
static int __cdecl G_Leave(void) { ++g_leaves; M(0x108000C) = -1, M(0x12E3E2C) = 3, M(0x107BF54) = 8; return 1; }
static int __cdecl G_Reset(void) { M(0x107BF54) = M(0x107BF58) = M(0x107BF5C) = 0; return 0; }
static int __cdecl G_Photo(int on) { if (on) M(0x12E3E2C) = 1; else M(0x12E3E2C) = 3; return 0; }
static int __cdecl G_Sound(int m) { M(0x108000C) = m; return 0; }
static int __cdecl G_Hud(void) { *(BYTE *)0x1079C30 = 1; return 0; }
static int __cdecl G_Beep(int id) { (void)id; return 0; }
static void Jump(DWORD va, void *f) { BYTE *p = (BYTE *)(ULONG_PTR)va; p[0] = 0xE9; *(int *)(p + 1) = (int)((BYTE *)f - (p + 5)); }
static BYTE g_in[0x400]; static DWORD g_heldNow;
static void Pad(int b, int d) { g_in[0x180 + b] = (BYTE)d; } static void Key(int dik, int d) { g_in[0x50 + dik] = d ? 0x80 : 0; }
static void Mouse(float x, float y, int l) { static float ox, oy; volatile int *m = (volatile int *)0x5FF268; m[1] = (x != ox || y != oy) ? 3 : 0, ox = x, oy = y; *(volatile float *)&m[7] = x / 1280, *(volatile float *)&m[8] = y / 720; memcpy((void *)(m + 12 + 9), (void *)(m + 9), 12); m[9] = l; }
// ---- v3.91.2 MTEXT: the game's text, as the exe does it (addresses in staging\v3912in\NOTES_MTEXT.md): the box's update, the spoken lines (their event runs
// in play only: task group 2; the paused list runs 0x40), the message script (the overlay's callback 0x50A5A0) and the two streams
#define BOX M(0x108CF60)
#define BOX_KIND M(0x108CF64)
#define BOX_TIMER (*(volatile float *)0x108CF68)
#define BOX_FLAGS M(0x108CF70)
static int g_txOn, g_txVoice, g_txDrawn, g_txPages, g_txAnswer, g_txScript, g_txSkips, g_txDc, g_mapOpened;
static int TxClick(int b) { return M(0x5FF268 + 36 + 4 * b) == 1 && M(0x5FF298 + 36 + 4 * b) == 0; }
static int TxKey(void) { return TxClick(0) || TxClick(1) || (M(0x1236C34) & 3); }  // confirm or cancel let go, a click
static void __cdecl TxScript(void)             // 0x50A5A0: a page that waits for its box, or a timed one
{
    ++g_txScript;
    if (M(0x108CE80) && (TxClick(1) || (M(0x1236C34) & 2))) ++g_txSkips;
    if ((M(0x108CEB4) & 15) == 5 || (M(0x108CEB4) & 15) == 6) ++M(0x108CE7C);
}
static int __cdecl TxStream(int i, int on) { M(0x13C0000 + 4 * i) = on; return 0; }
static void TxVoiceTick(void)                  // 0x4D1F60 in play: held in the tick of a request, else the line again and its frame
{
    if (!g_txVoice || M(0xFD5C20) != 0) return;
    BOX = 0;
    if (M(0x107BF58)) { M(0xFD1A88) = 1; return; }
    M(0xFD1A88) = 2, BOX = 8, BOX_KIND = 0, ++*(volatile short *)0xFD1A9A;
}
static void TxBoxTick(void)                    // 0x50BE60
{
    if (!BOX || BOX == 2 || BOX == 4) return;
    if (!(BOX_FLAGS & 2)) {
        if (BOX_KIND == 2 || BOX_KIND == 3) BOX_TIMER -= 0.016f;
        if ((BOX_KIND == 1 || BOX_KIND == 3) && TxKey()) ++g_txPages;
        if ((BOX_KIND == 4 || BOX_KIND == 5) && M(0x1236C30 + 16)) ++g_txAnswer;  // (a direction moves the cursor)
        if ((BOX_KIND == 4 || BOX_KIND == 5) && TxKey()) ++g_txAnswer;
    }
    ++g_txDrawn;
}
static void __cdecl TxDc(void) { ++g_txDc; }
static DWORD DcAskFrameAddr(void) { return (DWORD)(ULONG_PTR)TxDc; }  // discard.inc's own box
static int g_seenHeld, g_seenLetGo, g_seenClick;  // what the game would have acted on after our poll
static float g_mxNow = 5, g_myNow = 5; static int g_mlNow;
static void Tick(int k)
{
    volatile DWORD *const w = (volatile DWORD *)0x1236C30;
    static DWORD was;
    while (k-- > 0) {
        void(*cb)(void);
        DWORD h = 0;
        g_now += 16;
        if (g_in[0x180] || g_in[0x50 + 0x1C]) h |= 1; if (g_in[0x181] || g_in[0x50 + 1]) h |= 2; if (g_in[0x188]) h |= 4;  // confirm; back / pause; map
        w[0] = h, w[1] = was & ~h, was = h, w[3] = 0x55, w[5] = 0x3F800000, w[4] = g_in[0x50 + 0xCD] || g_in[0x188];
        Mouse(g_mxNow, g_myNow, g_mlNow);
        MfPoll();
        g_seenHeld = w[0] || w[3] || w[5], g_seenLetGo = w[1], g_seenClick = M(0x5FF268 + 36) == 1 && M(0x5FF298 + 36) == 0;
        MfRepair(); MfTick();
        if (M(0x107BF54) == 8) BOX_FLAGS &= ~2, M(0x107BF54) = M(0x107BF58) = M(0x107BF5C) = 0, M(0xFD5C20) = 0, G_Hud();
        else if (M(0x107BF54) == -1) M(0x107BF54) = 0, M(0x12E3E2C) = 1;
        else if (M(0x107BF54) == 0 && M(0x107BF58) == 1) M(0x107BF54) = 1, M(0xFD5C20) = 2, M(0x107BF58) = g_txOn ? 0 : 1;
        cb = (void(*)(void))(ULONG_PTR)M(0x107BF5C);
        if (M(0x107BF54) == 1 && cb) cb();
        if (g_txOn) TxVoiceTick();
        LiveFrame();
        if (g_txOn) TxBoxTick();
        if (M(0x12E3E2C) == 1) M(0x12E3E2C) = 2; else if (M(0x12E3E2C) == 3) M(0x12E3E2C) = 0;
        MfDraw();
    }
}
static int Play(void) { return !MfOpen() && !M(0x107BF54) && !M(0x107BF58) && !M(0x107BF5C) && !M(0xFD5C20) && !M(0x12E3E2C) && *(BYTE *)0x1079C30 == 1 && M(0x108000C) == -1 && LiveClean(); }
static int Up(void) { return MfOpen() && M(0x107BF54) == 1 && M(0xFD5C20) == 2 && g_mhSt.started; }
static void Fresh(void)
{
    memset(g_in, 0, sizeof g_in), memset(g_keyVk, 0, sizeof g_keyVk);
    *(void **)(g_in + 0xC) = g_padObj, g_rx = g_ry = 0, g_padFails = 0, g_front = g_drawOk = 1, g_mlNow = g_refuse = g_deny = g_boom = g_bridge = g_anom = 0, g_omCapX = g_omCapY = 0, g_mhOff = 0;
    G_Reset(), M(0x1236D4C) = 6, M(0x1236D50) = 2, M(0x1236D54) = 1, M(0x107BF50) = 1, M(0xFD5C20) = M(0x12E3E2C) = 0, M(0xFD5AA0) = M(0xFD5A74) = M(0xECB1B4) = M(0x137F98C) = M(0xFD5C28) = 0;
    *(float *)0x10A0F28 = 100, M(0x108000C) = -1, G_Hud(), g_mhSt.st = MFS_CLOSED, g_mhMute.on = 0, g_mhSayT = 0, g_mhUi.page = 0, g_mhUi.focus = 0, g_val[0] = 100, g_val[1] = 50, g_val[3] = 0;
    Tick(4);
}
#ifdef MENU_HOST_REAL_LIVE
static BYTE g_was[0x200], g_wasDrop[40];  // v3.87 M2B: the game's step lists and the photo's function, as before an opening
static void Keep(void) { memcpy(g_was, (void *)0x62BC00, sizeof g_was), memcpy(g_wasDrop, (void *)0x55A160, sizeof g_wasDrop); }
// the game takes its overlay away without us (the title, a load, a scene). Its own next state lets the sound go (a loaded room: 0x56E960(-1), extramenu.inc 842; the others [inferred])
static void Gone(int phase) { G_Reset(), M(0xFD5C20) = phase, M(0x12E3E2C) = 0, G_Sound(-1); }
static int Kept(void) { return !memcmp(g_was, (void *)0x62BC00, sizeof g_was) && !memcmp(g_wasDrop, (void *)0x55A160, sizeof g_wasDrop); }
#endif
static void F8(int ticks); static void HersHost(void);  // v3.115.0 X2
static void F8(int ticks) { g_keyVk[VK_F8] = 1, Tick(ticks), g_keyVk[VK_F8] = 0, Tick(1); }
static void PvHost(void);  // v3.88 P
// v3.90 HUD (the user, 2026-12-25): the window is Flat whatever HUD Style says; only the sample wears the HUD's style. One frame of the HUD page,
// split into the window's own triangles and the sample's box
static HstVtx g_own[2][MF_VTX], g_smp[2][MF_VTX]; static int g_ownN[2], g_smpN[2];
static void Split(int o, int common)           // common = the window may use the sheet only where every style's sheet is the same
{
    MfGeo g; int i, k, s;
    MhGeo(&g), g_ownN[o] = g_smpN[o] = 0; T(g.sample.h > 0);
    for (s = 0; s < g_shotSegN; ++s) for (i = g_shotSeg[s].first; i < (s + 1 < g_shotSegN ? g_shotSeg[s + 1].first : g_shotN); i += 3) {
        const HstVtx *v = g_shot + i; int in = 1;
        for (k = 0; k < 3; ++k) in &= v[k].x > g.sample.x - 1 && v[k].x < g.sample.x + g.sample.w && v[k].y > g.sample.y - 1 && v[k].y < g.sample.y + g.sample.h;
        if (in) { memcpy(g_smp[o] + g_smpN[o], v, 3 * sizeof *v), g_smpN[o] += 3; continue; }
        memcpy(g_own[o] + g_ownN[o], v, 3 * sizeof *v), g_ownN[o] += 3;
        if (common && g_shotSeg[s].tex == HST_ATLAS) for (k = 0; k < 3; ++k) {
            const float x = v[k].u * 1024, y = v[k].v * 1024;
            if (!((x >= 0 && x <= 32 && y >= 0 && y <= 32) || (x >= 480 && x <= 512 && y >= 0 && y <= 32) || (x >= 512 && x <= 1024 && y >= 512 && y <= 768) || (x >= 768 && x <= 1024 && y >= 768 && y <= 1024))) { T(!"a cell of one style's own"); return; }
        }
    }
}
static int Alike(const HstVtx *a, int n, const HstVtx *b, int m) { return n == m && n > 0 && !memcmp(a, b, n * sizeof *a); }
static void FlatShot(int o, int style) { Fresh(); g_mhUi.page = MFP_HUD, g_hudV[HUDR_STYLE] = style; F8(2); Tick(4); T(Up() && MfFocusPage() == MFP_HUD); g_mhOpenT = g_now, g_mhHplT = 0; MfDraw(); Split(o, g_cells); }
static void FlatWindow(void)
{
    static HstVtx v[MF_VTX]; static unsigned a[1024], b[1024];
    static const int kVis[7] = { HBT_STOCK, HBT_THERMAL, HBT_SPIRIT, HBT_NV, HBT_MONO, HBT_IR, HBT_SKETCH };
    HstBatch t; HstLook l; HstPick p; MfGeo g; int i, c, k, y, x, was = 0;
    g_w = 1280, g_h = 720, g_mhSize = 100, g_pvRows = 0;
    for (c = 0; c < 2; ++c) for (k = 0; k < 7; ++k) {
        g_cells = c, g_vis = kVis[k], FlatShot(0, HSS_FLAT);
        // the window's first triangles are the Flat panel's, in the HUD's colours and under this filter
        p.style = HSS_FLAT, p.colMain = g_hudV[HUDR_COLOUR], p.colLine = g_hudV[HUDR_LINE], p.colRing = g_hudV[HUDR_RING], p.opacity = 1.0f, p.bright = HudHiddenNow()->bright;
        HstLookMake(&l, &p, g_vis, 1.0f), l.cells = c, HstBegin(&t, v, MF_VTX, g_w, g_h), MhGeo(&g);
        HstPanel(&t, &l, HSP_WINDOW, g.win.x, g.win.y, g.win.x + g.win.w, g.win.y + g.win.h, 0.0f); T(t.n > 0 && !memcmp(v, g_shot, t.n * sizeof *v));
        for (i = 0; i < HSS_N; ++i) {
            FlatShot(1, i); T(Alike(g_own[0], g_ownN[0], g_own[1], g_ownN[1]));
            T(g_shotStyle == (i ? i : HSS_GLASS));                                // whose sheet the triangles need: HstDraw takes no other
            if (c && i && i != HSS_FLAT) T(!Alike(g_smp[0], g_smpN[0], g_smp[1], g_smpN[1]));  // the sample keeps the HUD's own style (without a sheet plain shapes stand in)
        }
        if (k) T(!Alike(g_own[0], g_ownN[0], g_shot, was) && memcmp(&g_own[0][0], v, sizeof *v) == 0);
        was = g_ownN[0];
    }
    // the filters give the window colours of its own; Health Colour gives it its accent; a new style still being made: the sheet's own style to HstDraw
    g_cells = 1, g_vis = HBT_STOCK, FlatShot(0, HSS_GRUNGE);
    for (k = 1; k < 7; ++k) { g_vis = kVis[k], FlatShot(1, HSS_GRUNGE); T(!Alike(g_own[0], g_ownN[0], g_own[1], g_ownN[1])); }
    g_vis = HBT_STOCK, i = g_hudV[HUDR_COLOUR], g_hudV[HUDR_COLOUR] = i + 1, FlatShot(1, HSS_GRUNGE); T(!Alike(g_own[0], g_ownN[0], g_own[1], g_ownN[1])); g_hudV[HUDR_COLOUR] = i;
    g_baked = HSS_GRUNGE, FlatShot(1, HSS_ABSTRACT); T(g_shotStyle == HSS_GRUNGE && Alike(g_own[0], g_ownN[0], g_own[1], g_ownN[1]) && Alike(g_smp[0], g_smpN[0], g_smp[1], g_smpN[1])); g_baked = 0;
    // the white texel, the dot, the icons and the small letters are the same in every style's sheet
    for (y = 0; y < 1024; y += y < 31 ? 1 : y < 512 ? 481 : 5) for (HstAtlasRow(HSS_GLASS, y, a), i = HSS_GLASS + 1; i < HSS_N; ++i) {
        HstAtlasRow(i, y, b); x = y < 32 ? !memcmp(a, b, 32 * 4) && !memcmp(a + 480, b + 480, 32 * 4) : y < 768 ? !memcmp(a + 512, b + 512, 512 * 4) : !memcmp(a + 768, b + 768, 256 * 4); T(x);
    }
    g_cells = 0, g_hudV[HUDR_STYLE] = 1;
}
// ---------------------------------------------------------------- v3.91.2 MTEXT: the menu over the game's text
static void TxFresh(void)
{
    g_txOn = 0, g_txVoice = 0;
    memset((void *)0x108CE70, 0, 0x1A0), memset((void *)0xFD1A88, 0, 0x18), memset((void *)0x13CD790, 0, 0xA0), M(0x13C0000) = M(0x13C0004) = 0;
    Fresh(); g_txOn = 1, g_txPages = g_txAnswer = g_txScript = g_txSkips = g_txDc = 0, g_mxNow = g_myNow = 5;
}
static void TxClose(int how)  // B, F8, Esc, the cross by mouse, right click, Back; each held for a while
{
    if (how == 0) Pad(1, 1); else if (how == 1) g_keyVk[VK_F8] = 1; else if (how == 2) Key(1, 1); else if (how == 5) Pad(8, 1);
    else if (how == 3) { MfGeo g; MhGeo(&g); g_mxNow = g.cross.x + 8, g_myNow = g.cross.y + 8; Tick(2); g_mlNow = 1; }
    if (how == 4) M(0x5FF268 + 40) = 1;
    Tick(1); if (how == 4) M(0x5FF298 + 40) = 1; Tick(5);
    Pad(1, 0), Pad(8, 0), g_keyVk[VK_F8] = 0, Key(1, 0), g_mlNow = 0, M(0x5FF268 + 40) = M(0x5FF298 + 40) = 0; Tick(6); g_mxNow = g_myNow = 5; Tick(1);
}
static void TxOverlay(DWORD cb, int state, int code, int box, int kind)  // a text of the game over its own overlay
{
    M(0x107BF54) = 1, M(0x107BF58) = 0, M(0x107BF5C) = (int)cb, M(0xFD5C20) = 2, M(0x12E3E2C) = 2, M(0x108000C) = 2, *(BYTE *)0x1079C30 = 0;
    M(0x107BF50) = 0, M(0xFD5C28) = 1, M(0x10A1914) = 1;                       // as an examine event leaves them
    M(0x108CE70) = state, M(0x108CE80) = 1, M(0x108CE8C) = 1, M(0x108CEB4) = (int)(0xFFFF0100u | code), BOX = box, BOX_KIND = kind, BOX_TIMER = 3.0f, M(0x108CF90) = 1;
}
static void TextHost(void)
{
    static const struct { const char *name; int state, code, box, kind; } k[] = { { "examine text (a key)", 0, 1, 1, 1 }, { "a timed page", 0, 1, 1, 2 }, { "a key or its time", 0, 1, 1, 3 }, { "yes / no", 0, 2, 3, 5 },
        { "answers in the text", 0, 2, 3, 4 }, { "a page in the middle", 3, 3, 6, 1 }, { "a memo with its picture", 8, 4, 6, 1 }, { "item text over a picture", 8, 9, 1, 1 }, { "a timed line (the cassette)", 0, 5, 7, 1 }, { "the pause between two lines", 0, 6, 0, 0 } };
    int i, h, j, bad0;
    Jump(0x50A5A0, TxScript), Jump(0x5698B0, TxStream);
    // a spoken line (radio, Eileen, the voices of the worlds): the key, Back held, the pause menu's row
    for (h = 0; h < 3; ++h) for (i = 0; i < 6; ++i) {
        bad0 = bad; TxFresh(); g_txVoice = 1; Tick(10); T(BOX == 8); T(Play());
        if (h == 0) F8(2); else if (h == 1) Pad(8, 1), Tick(40), Pad(8, 0); else { M(0x107BF54) = 2, M(0xFD5C20) = 2, M(0x12E3E2C) = 2; T(!MfFromPause()); G_Leave(); --g_leaves; }
        Tick(6); T(Up()); j = *(volatile short *)0xFD1A9A; Tick(200); T(Up() && *(volatile short *)0xFD1A9A == j && M(0x108000C) == 2);  // the line stands, the voice stands (pause mode 2)
        TxClose(i); T(Play() && BOX == 8 && *(volatile short *)0xFD1A9A > j && *(volatile short *)0xFD1A9A < j + 14);
        if (bad != bad0) printf("  ^ a spoken line, way in %d, way out %d\n", h, i);
    }
    // a page of the box in play, without an overlay: it stands frozen under the menu
    for (i = 0; i < 6; ++i) { TxFresh(); BOX = 1, BOX_KIND = 3, BOX_TIMER = 50; Tick(2); F8(2); Tick(6); T(Up() && (BOX_FLAGS & 2)); { const float t = BOX_TIMER; g_mhUi.focus = 1; Pad(0, 1), Tick(3), Pad(0, 0), Tick(100); T(Up() && BOX_TIMER == t); }
        TxClose(i); T(Play() && BOX == 1 && !g_txPages && !(BOX_FLAGS & 2)); Pad(0, 1), Tick(2), Pad(0, 0), Tick(1); T(g_txPages == 1); }
    // text over the game's own overlay: the same page, its time, its question
    for (h = 0; h < 11; ++h) for (i = 0; i < 6; ++i) {
        const int dc = h == 10, line = !dc && (k[h].code == 5 || k[h].code == 6); const DWORD cb = dc ? DcAskFrameAddr() : 0x50A5A0; BYTE keep[0x1A0]; float t; int n0, d0;
        bad0 = bad; TxFresh(); if (dc) TxOverlay(cb, 0, 0, 3, 5); else TxOverlay(cb, k[h].state, k[h].code, k[h].box, k[h].kind);
        M(0x13CD790) = 2, M(0x13CD798) = 0x4E8E, M(0x13CD7E0) = 0; Tick(3); T(!g_txPages && !g_txAnswer);
        n0 = g_leaves; F8(2); Tick(4); T(Up() && MfOpen()); g_mhUi.focus = 1; memcpy(keep, (void *)0x108CE70, sizeof keep), t = BOX_TIMER, j = g_txScript + g_txDc, d0 = g_txDrawn;
        T(M(0x13C0000) == line && M(0x13CD790) == (line ? 3 : 2));             // the recording waits with its lines
        Pad(0, 1), Tick(3), Pad(0, 0), Tick(3), Key(0xCD, 1), Tick(2), Key(0xCD, 0), Tick(100); T(Up() && g_txScript + g_txDc == j && !memcmp(keep, (void *)0x108CE70, sizeof keep) && BOX_TIMER == t);
        if (!dc && k[h].box) T(g_txDrawn > d0 + 100);                          // the text stays on the screen
        TxClose(i); T(!MfOpen() && g_leaves == n0 && M(0x107BF54) == 1 && (DWORD)M(0x107BF5C) == cb && M(0xFD5C20) == 2 && M(0x12E3E2C) == 2 && LiveClean());
        T(BOX == (dc ? 3 : k[h].box) && !(BOX_FLAGS & 2) && !g_txPages && !g_txAnswer && !g_txSkips && g_txScript + g_txDc > j && M(0x13CD790) == 2 && !M(0x13C0000) && !g_anom);
        T(M(0x107BF50) == 0 && M(0xFD5C28) == 1 && M(0x10A1914) == 1 && M(0x108000C) == 2);
        if (!line && !dc) { Pad(1, 1), Tick(2), Pad(1, 0), Tick(1); T(k[h].kind == 2 || g_txPages + g_txAnswer == 1); }  // the next press is the text's
        F8(2); Tick(4); T(Up()); TxClose(0); T((DWORD)M(0x107BF5C) == cb);     // and once more
        if (bad != bad0) printf("  ^ %s, way out %d\n", dc ? "Discard Broken's question" : k[h].name, i);
    }
    // Back held over a question: half a second opens, its let-go is not the text's
    TxFresh(); TxOverlay(0x50A5A0, 0, 2, 3, 5); Tick(2); Pad(8, 1); Tick(1); g_txAnswer = 0; Pad(0, 0); g_in[0x188] = 1; Tick(40); T(Up()); j = g_txAnswer; Tick(50); Pad(8, 0); Tick(3); T(Up() && g_txAnswer == j); TxClose(5); T(!MfOpen() && g_txAnswer == j && BOX == 3 && M(0x107BF5C) == 0x50A5A0);
    // a fault, or the overlay taken away: the text has its overlay back, nothing stays frozen
    for (i = 0; i < 2; ++i) { TxFresh(); TxOverlay(0x50A5A0, 0, 5, 7, 1); M(0x13CD790) = 2; Tick(2); F8(2); Tick(4); T(Up()); if (i) G_Reset(), M(0xFD5C20) = 0; else g_mhOff = 0, MhOff("the test", 1);
        T(i || M(0x107BF5C) == 0x50A5A0); Tick(3); T(!MfOpen() && !(BOX_FLAGS & 2) && M(0x13CD790) == 2 && !M(0x13C0000) && M(0x107BF54) == !i && LiveClean()); g_mhOff = 0; }
    // refused: between two pages (tried again: it opens when the page is there), a picture that loads, an event that runs without a text overlay, another overlay
    TxFresh(); TxOverlay(0x50A5A0, 0, 1, 2, 1); F8(2); Tick(10); T(!Up() && g_mhSt.st == MFS_ASKED); BOX = 1; Tick(3); T(Up()); TxClose(0);
    TxFresh(); TxOverlay(0x50A5A0, 9, 4, 0, 0); g_mhSay[0] = 0; F8(2); Tick(80); T(!MfOpen() && !strcmp(g_mhSay, "Not while the game runs an event") && M(0x107BF5C) == 0x50A5A0);
    TxFresh(); BOX = 7; M(0x107BF50) = 0, M(0x10A1914) = 1; g_mhSay[0] = 0; F8(2); Tick(80); T(!MfOpen() && !strcmp(g_mhSay, "Not while the game runs an event") && BOX == 7);
    TxFresh(); TxOverlay(0x571130, 0, 1, 3, 5); g_mhSay[0] = 0; F8(2); T(!MfOpen() && !strcmp(g_mhSay, "Close the other menu first") && M(0x107BF5C) == 0x571130);
    TxFresh(); g_txOn = 0; M(0x107BF50) = 1, M(0x10A1914) = 0;
}
static void StickHost(void)  // v3.102.0 STICK: the right stick moves the window, its click puts it back, the place is saved on letting go
{
    MfGeo g;
    float px, x0;
    int w, i;
    Fresh(); F8(2); Tick(3); T(Up()); g_mhUi.px = 0.5f, g_mhUi.py = 0.5f;
    w = g_iniW; g_rx = 150, g_ry = -100; Tick(60); T(g_mhUi.px == 0.5f && g_mhUi.py == 0.5f && g_iniW == w);  // the dead zone
    g_rx = 1000, g_ry = 0; Tick(10); T(g_mhUi.px > 0.5f && g_mhUi.py == 0.5f && g_iniW == w && g_mhIsPad);      // moving: nothing written yet
    x0 = g_mhUi.px; MhGeo(&g); T(g.win.x + g.win.w <= g_w && !M(0x1236C30) && !M(0x1236C54));
    g_rx = 0; Tick(2); T(g_iniW == w + 2 && !strcmp(g_iniKey, "PosY"));                                           // let go: the place is in the file
    Tick(30); T(g_iniW == w + 2 && g_mhUi.px >= x0);
    g_rx = -1000, g_ry = -1000; Tick(600); T(g_mhUi.px == 0.0f && g_mhUi.py == 0.0f); MhGeo(&g); T(g.win.x >= 0 && g.win.y >= 0);  // the edges
    g_rx = 1000, g_ry = 1000; Tick(900); T(g_mhUi.px == 1.0f && g_mhUi.py == 1.0f); MhGeo(&g); T(g.win.x + g.win.w <= g_w + 0.5f && g.win.y + g.win.h <= g_h + 0.5f);
    g_rx = g_ry = 0; Tick(2); g_mhUi.px = 0.2f, g_mhUi.py = 0.2f; w = g_iniW; i = g_mhUi.focus;
    Pad(11, 1); Tick(2); Pad(11, 0); Tick(2); T(Up() && g_mhUi.px == 1.0f && g_mhUi.py == 0.5f && g_iniW == w + 2 && g_mhUi.focus == i);  // RS Click
    g_mhUi.px = 0.5f; g_padFails = 1, g_rx = 1000; Tick(20); T(g_mhUi.px == 0.5f); g_padFails = 0; Tick(20); T(g_mhUi.px == 0.5f);  // not read: centred first
    g_rx = 0; Tick(2); g_rx = -1000; Tick(5); T(g_mhUi.px < 0.5f);
    px = g_mhUi.px, g_front = 0; Tick(10); T(g_mhUi.px == px); g_front = 1; Tick(10); T(g_mhUi.px == px);           // another window: held does nothing
    g_rx = 0; Tick(2); g_mhUi.px = 0.5f, g_mhUi.grab = MFH_SCROLL, g_mlNow = 1, g_rx = -1000; Tick(5); T(g_mhUi.px == 0.5f); g_mlNow = 0; Tick(5); T(g_mhUi.px < 0.5f);  // a drag holds it
    g_rx = 0; Tick(2); Pad(2, 1); Tick(2); px = g_mhUi.px, g_rx = -1000; Tick(5); T(g_mhUi.hide && g_mhUi.px == px); Pad(2, 0);                              // hidden: stays
    g_rx = 0; Tick(3);
    w = g_iniW; g_rx = 1000; Tick(4); Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play() && g_iniW == w + 2);          // closed while pushed: saved
    px = g_mhUi.px; F8(2); Tick(20); T(Up() && g_mhUi.px == px); g_rx = 0; Tick(2); g_rx = 1000; Tick(5); T(g_mhUi.px > px || px == 1.0f);  // held at the opening
    g_rx = 0; Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play());
    Fresh(); Pad(11, 1); F8(2); Tick(3); g_mhUi.px = 0.3f; Tick(3); T(Up() && g_mhUi.px == 0.3f); Pad(11, 0); Tick(2); Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play());  // held click
    // read back at the next start; a broken value is the default
    { static const struct { const char *x, *y; float px, py; } k[] = { { "250", "750", 0.25f, 0.75f }, { "junk", "", 1.0f, 0.5f }, { "-5", "99999", 0.0f, 1.0f }, { "12x", " 40 ", 1.0f, 0.04f } };
      for (i = 0; i < 4; ++i) { g_iniX = k[i].x, g_iniY = k[i].y, MfInstall(); T(fabsf(g_mhUi.px - k[i].px) < 1e-4f && fabsf(g_mhUi.py - k[i].py) < 1e-4f); }
      g_iniX = g_iniY = NULL, MfInstall(); }
}
static void HersHost(void)  // v3.115.0 X2: [Menu] Enabled=0 with Playable Eileen's table: the pause's row opens one page; nothing else of the menu runs
{
    static const int kKey[2] = { 0x10, 0x12 }, kBtn[2] = { 4, 5 };
    const int mc = g_mcTicks, mca = g_mcaTicks, pre = g_preReads; int i, k, l, w; MfGeo g;
#define HERS() (Fresh(), g_mhUi.page = MFP_EILEEN)
#define STILL() (g_mcTicks == mc && g_mcaTicks == mca && g_preReads == pre)
    g_extraTick = NULL, g_mhHers = 1, g_mfOne = MFP_EILEEN, g_mhVk = 0, g_mhPadHold = 0, g_prwOn = 0;
    HERS(); T(!strcmp(MfRowsReach(), "the pause menu has no Extra Menu")); g_extraTick = (void (*)(void))TxDc; T(!MfRowsReach()); g_hstOff = 1; T(MfRowsReach() != NULL); g_hstOff = 0;
    g_mhKeys.dead = 123, w = g_wants; F8(5), Pad(8, 1), Tick(60), Pad(8, 0), Tick(5); MfSay("x"); T(g_mhKeys.dead == 123); T(!MfOpen() && !MfPauseRow() && !g_mhSayT && g_wants == w && STILL());
    g_prwOn = 1; T(MfPauseRow() && MfPauseReady()); F8(40), Pad(8, 1), Tick(60), Pad(8, 0), Tick(5); MfSay("x"); T(!MfOpen() && !g_mhSayT && g_wants > w && STILL() && Play());
    for (l = 0; l < 2; ++l) for (i = 0; i < 3; ++i) {      // inside the pause, or after it closed; closed by Esc, B, the cross
        HERS(); M(0x107BF54) = 2, M(0x107BF58) = 2, M(0xFD5C20) = 2, M(0x12E3E2C) = 2, G_Sound(0), *(BYTE *)0x1079C30 = 0;
        g_bridge = l; T(MfFromPause() == l); if (!l) G_Leave(), --g_leaves;
        Tick(12); T(Up() && MfFocusPage() == MFP_EILEEN && g_draws > 0);
        for (k = 0; k < 2; ++k) { Key(kKey[k], 1), Tick(3), Key(kKey[k], 0), Tick(3); T(Up() && MfFocusPage() == MFP_EILEEN); Pad(kBtn[k], 1), Tick(3), Pad(kBtn[k], 0), Tick(3); T(Up() && MfFocusPage() == MFP_EILEEN); }
        MhGeo(&g); T(g.rail.w == 0.0f && g.win.x >= 0.0f);
        for (k = 0; k < 26; ++k) { g_mxNow = g.win.x + (k & 1 ? 30.0f : 6.0f) * g.u, g_myNow = g.win.y + g.head.h + 4.0f * g.u + (g.win.h - g.head.h - 8.0f * g.u) * k / 26.0f; if (k & 1 && g_myNow >= g.rows.y && g_myNow < g.foot.y) continue; g_mlNow = 1, Tick(2), g_mlNow = 0, Tick(2); T(Up() && MfFocusPage() == MFP_EILEEN && g_mhUi.rail < 0); }
        T(STILL());
        {   // the picture: no strip, no icons, no cap for another page; with all pages the same rows have them (so the numbers below are theirs)
            static HstBatch b; static HstVtx vtx[MF_VTX]; HstLook look; HstPick pick; MfView v; int q, strip, nv[2], nc[2]; float wd[2];
            memset(&pick, 0, sizeof pick), pick.style = HSS_FLAT, pick.opacity = 1.0f, pick.bright = 100, HstLookMake(&look, &pick, 0, 1.0f);
            memset(&v, 0, sizeof v), v.g = &g, v.p = &g_mhPage, v.ui = &g_mhUi, v.an = &g_mhAn; MhCaps(&v);
            for (q = 0; q < 2; ++q) {
                g_mfOne = q ? -1 : MFP_EILEEN; MhGeo(&g);
                HstBegin(&b, vtx, MF_VTX, FxW(), FxH()); MfPaint(&b, &look, HstFontNow(), &v); nv[q] = b.n;
                HstBegin(&b, vtx, MF_VTX, FxW(), FxH()); wd[q] = MfPaintCaps(&b, &look, HstFontNow(), &v, 100, 100, 9999) / g.u, nc[q] = b.n;
            }
            // what the strip is made of, drawn by itself: its panel, the chosen page's panel, the icons
            HstBegin(&b, vtx, MF_VTX, FxW(), FxH()); HstPanel(&b, &look, HSP_RAIL, g.win.x + 2.0f * g.u, g.win.y + 2.0f * g.u, g.win.x + MF_RAIL * g.u, g.win.y + g.win.h - 2.0f * g.u, 0.0f);
            for (q = 0; q < MF_PAGES; ++q) {
                const float pitch = MfTabPitch(&g), cy = g.rail.y + (12.0f + pitch * ((float)q + 0.5f)) * g.u, half = 0.5f * (pitch - 3.0f < 42.0f ? pitch - 3.0f : 42.0f) * g.u;
                if (q == MFP_EILEEN) HstPanel(&b, &look, HSP_ROW, g.win.x + 7.0f * g.u, cy - half, g.win.x + 53.0f * g.u, cy + half, 1.0f);
                MfRailIcon(&b, &look, HstFontNow(), q, g.win.x + 30.0f * g.u, cy, g.u, look.text);
            }
            strip = b.n;
            g_mfOne = MFP_EILEEN; MhGeo(&g);
            if (!l && !i) printf("the window alone: %d vertices, with the strip %d (strip %d, caps %d); its caps %.0f and %.0f units\n", nv[0], nv[1], strip, nc[1] - nc[0], wd[0], wd[1]);
            T(nv[1] - nv[0] == strip + nc[1] - nc[0] && nc[1] > nc[0] && wd[0] + 20.0f < wd[1]);
        }
        if (i == 0) Key(1, 1); else if (i == 1) Pad(1, 1); else g_mxNow = g.cross.x + 8, g_myNow = g.cross.y + 8, Tick(2), g_mlNow = 1;
        Tick(3); T(!MfOpen()); Key(1, 0), Pad(1, 0), g_mlNow = 0, g_mxNow = g_myNow = 5; Tick(12); T(Play() && STILL());
    }
    HERS(); M(0x107BF54) = 2, M(0x107BF58) = 2, M(0xFD5C20) = 2, g_bridge = 0; T(!MfFromPause()); G_Leave(), --g_leaves; M(0xECB1B4) = 1; Tick(8); T(!MfOpen() && !strcmp(g_mhSay, "Not during a scene") && g_mhSayT); M(0xECB1B4) = 0;  // its own answer is said
    HERS(); g_bridge = 1, M(0x107BF54) = 2, M(0x107BF58) = 2, M(0xFD5C20) = 2, M(0x12E3E2C) = 2, G_Sound(0), *(BYTE *)0x1079C30 = 0; T(MfFromPause()); Tick(12); T(Up()); g_prwOn = 0; Tick(8); T(Play() && !MfPauseRow() && STILL());  // she went away under it
    Fresh(), g_mhHers = 0, g_mfOne = -1, g_mhVk = VK_F8, g_mhPadHold = 1, g_extraTick = NULL;
}
int main(void)
{
    DWORD o; int i, k, l;
    if ((DWORD)(ULONG_PTR)g_arena > 0x4F5000 || (DWORD)(ULONG_PTR)g_arena + sizeof g_arena < 0x1400000) return printf("the block lies at %p\n", g_arena), 2;
    VirtualProtect(g_arena, sizeof g_arena, PAGE_EXECUTE_READWRITE, &o);
    { static const struct { DWORD va; BYTE b[8]; int c; } s[] = { { 0x4F8DD0, { 0xA1, 0x50, 0xBF, 7, 1, 0x85, 0xC0 }, 7 }, { 0x4F8E40, { 0xA1, 0x54, 0xBF, 7, 1, 0x85, 0xC0 }, 7 }, { 0x4F8E60, { 0xE8, 0x8B, 0xA3, 0xF0, 0xFF }, 5 },
          { 0x4F8B80, { 0x33, 0xC0, 0x50, 0xA3, 0x54, 0xBF, 7, 1 }, 8 }, { 0x55A160, { 0x8B, 0x44, 0x24, 4, 0x85, 0xC0, 0x74, 0x14 }, 8 }, { 0x56E960, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 8 }, 6 }, { 0x4F5070, { 0xC6, 5, 0x30, 0x9C, 7, 1, 1 }, 7 } };
      *(void **)0x6E8EA4 = g_in, M(0x107A1A0 + 4 * 0x11) = 1, M(0x107A1A0 + 4) = 2, M(0x107A1A0 + 8) = 4;
      // the install: off, a wrong byte, no hook, a key in use, good
      for (i = 0; i < 7; ++i) memcpy((void *)(ULONG_PTR)s[i].va, s[i].b, s[i].c);
      // v3.115.0 X2: off = no key, no row, no tick, no anomaly line; a wrong byte is only a reason (perows.inc says it, and only beside Playable Eileen)
      T(!MfHersOnly() && g_mfOne == -1); g_enabled = 0;
      for (i = 0; i < 7; ++i) { *(BYTE *)(ULONG_PTR)s[i].va ^= 1, MfInstall(); T(!g_mhOn && !MfPauseRow() && !g_anom && !strcmp(MfRowsReach(), "the game's overlay code is not the stock one")); g_prwOn = 1, Tick(3), g_prwOn = 0; T(!g_mcTicks && !g_wants); *(BYTE *)(ULONG_PTR)s[i].va ^= 1; }
      g_qsTickOn = 0, MfInstall(); T(!g_mhOn && !g_anom); g_qsTickOn = 1;
      MfInstall(); T(g_mhOn && MfHersOnly() && !MfPauseRow() && !MfKeyVk() && !g_mhPadHold && !g_anom && g_mfOne == MFP_EILEEN && g_mhUi.page == MFP_EILEEN && !strcmp(g_lastLog, "floating menu: off ([Menu] Enabled=0)"));
      F8(3); Pad(8, 1), Tick(60), Pad(8, 0), Tick(3); T(!MfOpen() && !g_mcTicks && !g_mcaTicks && !g_wants);
      g_enabled = 1, g_mhHers = 0, g_mhHersNo = NULL, g_mfOne = -1, g_mhUi.page = 0, g_mhOn = 0;
      for (i = 0; i < 7; ++i) { *(BYTE *)(ULONG_PTR)s[i].va ^= 1, k = g_anom, MfInstall(); T(!g_mhOn && g_anom == k + 1); *(BYTE *)(ULONG_PTR)s[i].va ^= 1; }
      g_omReady = 0, MfInstall(); T(!g_mhOn); g_omReady = 1, g_skVk = VK_F8, MfInstall(); T(g_mhOn && !MfKeyVk()); g_skVk = 0, g_mhOn = 0, MfInstall(); T(g_mhOn && MfKeyVk() == VK_F8); }
    memcpy((void *)0x573370, "\xE9\xAB\x61\xFF\xFF", 5), memcpy((void *)0x569520, "\xB8\x01\x00\x00\x00\xC3", 6);  // v3.88 MERGE: the read queue is empty
    Jump(0x5736D0, G_PvBank), Jump(0x4F8DD0, G_May), Jump(0x4F8E40, G_Cb), Jump(0x4F8E60, G_Leave), Jump(0x4F8B80, G_Reset), Jump(0x55A160, G_Photo), LiveSetup(), Jump(0x56E960, G_Sound), Jump(0x4F5070, G_Hud), Jump(0x56CC40, G_Beep);
    // ---- F8: opens, the held key does nothing, let go and pressed again closes; play is as it was
    Fresh(); T(Play()); g_keyVk[VK_F8] = 1; Tick(1); T(MfOpen() && !Up()); Tick(3); T(Up() && g_live == g_liveLeft + 1); Tick(200); T(Up()); g_keyVk[VK_F8] = 0; Tick(5); T(Up() && !g_seenHeld);
    k = g_leaves; g_keyVk[VK_F8] = 1; Tick(1); T(g_leaves == k + 1 && g_live == g_liveLeft); T(MfOpen()); Tick(1); T(Play()); g_keyVk[VK_F8] = 0; Tick(6); T(Play() && g_seenHeld);
    T(g_mcOpenTicks > 100 && g_mcTicks > g_mcOpenTicks && g_draws > 100);
    T(g_mcaTicks == g_mcTicks);  // v3.91 CHA: menucheat_a.inc ticks beside menucheat.inc, also while the menu is open
    // ---- the closing press does not reach the game: B, Esc, the cross by mouse
    for (i = 0; i < 2; ++i) {
        Fresh(); F8(2); Tick(3); T(Up()); if (i) Key(1, 1); else Pad(1, 1); Tick(1); for (k = 0; k < 30; ++k) { Tick(1); T(!MfOpen() && !g_seenHeld && !g_seenLetGo); }
        if (i) Key(1, 0); else Pad(1, 0); Tick(1); T(!g_seenLetGo && !g_seenHeld); Tick(1); T(!g_seenLetGo); Tick(3); T(Play() && g_seenHeld);
        if (i) Key(1, 1); else Pad(1, 1); Tick(1); if (i) Key(1, 0); else Pad(1, 0); Tick(1); T(g_seenLetGo);  // the next one is the game's again
    }
    Fresh(); F8(2); Tick(3); { MfGeo g; MhGeo(&g); g_mxNow = g.cross.x + 8, g_myNow = g.cross.y + 8; } Tick(2); g_mlNow = 1; Tick(1); T(!MfOpen() || g_mhSt.st == MFS_LEAVING); for (k = 0; k < 20; ++k) { Tick(1); T(!g_seenClick); } g_mlNow = 0; Tick(5); T(Play()); g_mlNow = 1; Tick(1); T(g_seenClick); g_mlNow = 0; g_mxNow = g_myNow = 5; Tick(1);
    // a stick held through the closing does not keep the mute up
    Fresh(); F8(2); Tick(3); g_omCapY = 900; Pad(1, 1); Tick(2); Pad(1, 0); Tick(4); T(Play() && g_seenHeld); g_omCapY = 0;
    // ---- Back: a tap is the game's, held 0.5 s opens, its let-go is eaten, held on it does nothing, a tap closes
    Fresh(); Pad(8, 1); Tick(10); T(!MfOpen()); Pad(8, 0); Tick(1); T(g_seenLetGo == 4 && !MfOpen()); Tick(3);
    Pad(8, 1); Tick(36); T(Up()); Tick(300); T(Up()); Pad(8, 0); Tick(1); T(Up() && !g_seenLetGo); Tick(20); T(Up()); Pad(8, 1); Tick(2); Pad(8, 0); for (k = 0; k < 6; ++k) { Tick(1); T(!g_seenLetGo); } T(Play());
    Fresh(); M(0xFD5C28) = 1; Pad(8, 1); Tick(33); Pad(8, 0); Tick(1); T(!g_seenLetGo && !MfOpen()); M(0xFD5C28) = 0; Tick(80); Fresh();        // refused: the map does not open either
    M(0xFD5C20) = 1; Pad(8, 1); Tick(20); M(0xFD5C20) = 0; Tick(100); T(!MfOpen()); Pad(8, 0); Tick(3); T(!MfOpen());                             // a cut-scene in the hold
    // ---- the pause menu's row: inside the pause (bridge), or after it closed; the confirm by pad, key, mouse is dead until let go
    for (i = 0; i < 3; ++i) for (l = 0; l < 2; ++l) {
        Fresh(); M(0x107BF54) = 2, M(0x107BF58) = 2, M(0xFD5C20) = 2, M(0x12E3E2C) = 2, G_Sound(0), *(BYTE *)0x1079C30 = 0; g_mhUi.focus = 2, k = g_acts;
        { MfGeo g; MfBox b; MhLoad(1), MhGeo(&g), MfRowBox(&g, 1, &b); g_mxNow = b.x + 20, g_myNow = b.y + 20; }                                 // the pointer lies on "Go", which closes the menu
        if (i == 0) Pad(0, 1); else if (i == 1) Key(0x1C, 1); else g_mlNow = 1;
        g_bridge = l; T(MfPauseReady() && MfFromPause() == l); if (!l) { T(g_mhSt.st == MFS_ASKED); G_Leave(); --g_leaves; }                         // (0: stock Resume, 0x4F90C2: sound, photo end, sub-mode 8)
        Tick(8); T(Up()); Tick(100); T(Up() && g_acts == k); Pad(0, 0), Key(0x1C, 0), g_mlNow = 0; Tick(20); T(Up() && g_acts == k);
        if (i == 0) Pad(0, 1); else if (i == 1) Key(0x1C, 1); else g_mlNow = 1;
        Tick(1); T(g_acts == k + 1); Pad(0, 0), Key(0x1C, 0), g_mlNow = 0; Tick(8); T(Play());                                                      // pressed anew it works; then straight into play
        g_mxNow = g_myNow = 5;
    }
    // ---- refusals: a notice, nothing touched
    { static const struct { DWORD a; int v; const char *say; int waits; } r[] = { { 0xECB1B4, 1, "Not during a scene", 0 }, { 0xFD5C20, 1, "Not during a scene", 0 }, { 0xFD5A74, 1, "Not right now", 1 }, { 0xFD5AA0, 1, "Not right now", 1 },
          { 0x137F98C, 1, "Not right now", 1 }, { 0xFD5C28, 1, "Not while the game runs an event", 1 }, { 0x107BF50, 0, "Not while the game runs an event", 1 }, { 0x1236D4C, 1, "", 0 }, { 0x1236D54, 2, "", 0 }, { 0x10A0F28, 0, "", 0 } };
      for (i = 0; i < 10; ++i) { Fresh(); g_mhSay[0] = 0; o = M(r[i].a); M(r[i].a) = r[i].v; k = g_leaves; F8(2); T(!Up() && (r[i].waits != 0) == (g_mhSt.st == MFS_ASKED)); Tick(70); T(!MfOpen() && g_leaves == k && !strcmp(g_mhSay, r[i].say) && !M(0x107BF54)); M(r[i].a) = (int)o; } }
    Fresh(); M(0x107BF54) = 2, M(0x107BF58) = 2, M(0xFD5C20) = 2; g_mhSay[0] = 0; F8(2); T(!strcmp(g_mhSay, "Close the other menu first") && M(0x107BF54) == 2);
    Fresh(); M(0x137F98C) = 1; F8(2); Tick(20); M(0x137F98C) = 0; Tick(4); T(Up());                                                                  // a fade that ends in time
    Fresh(); g_refuse = 1; F8(2); Tick(80); T(!MfOpen() && !strcmp(g_mhSay, "Not while the game runs an event")); Fresh(); g_deny = 1; F8(1); Tick(4); T(Play() && g_anom); Fresh(); g_front = 0; F8(3); T(!MfOpen());
    Fresh(); g_keyVk[VK_CONTROL] = 1; F8(3); T(!MfOpen()); g_keyVk[VK_CONTROL] = 0;
    // ---- a scene, a door, a death between the request and the first call: taken back, the scene's phase stays
    for (i = 0; i < 3; ++i) { Fresh(); g_keyVk[VK_F8] = 1; Tick(1); T(M(0x107BF58) == 1); g_keyVk[VK_F8] = 0; if (i == 0) M(0xFD5C20) = 1, M(0xECB1B4) = 1; else if (i == 1) M(0xFD5AA0) = 1; else *(float *)0x10A0F28 = 0; k = g_live; Tick(3);
        T(!MfOpen() && !M(0x107BF54) && !M(0x107BF58) && M(0xFD5C20) == (i == 0) && !M(0x12E3E2C) && M(0x108000C) == -1 && g_live == k); T(*(BYTE *)0x1079C30 == (i == 2)); }
    // ---- the overlay is taken away under us (a load): no leave call into it
    Fresh(); F8(2); Tick(4); T(Up()); k = g_leaves; G_Reset(), M(0xFD5C20) = 0; Tick(3); T(!MfOpen() && g_leaves == k && g_live == g_liveLeft && g_anom == 1);
    // ---- another window in front in the middle of a drag; the change is saved, the menu stays
    Fresh(); F8(2); Tick(4); { MfGeo g; MfBox b; MhGeo(&g); MfTrackBox(&g, 0, &b); g_mxNow = b.x + 0.9f * b.w, g_myNow = b.y + 9; } Tick(1); g_mlNow = 1; Tick(3); T(g_val[1] > 85); k = g_saves; g_front = 0; Tick(50); T(MfOpen() && g_saves == k + 1 && !g_mhUi.grab); g_front = 1; Tick(50); T(Up() && !g_mhUi.grab); g_mlNow = 0; Tick(3);
    // the place: one write a drag
    { MfGeo g; MhGeo(&g); g_mxNow = g.head.x + 30, g_myNow = g.head.y + 20; } Tick(1); g_mlNow = 1; Tick(2); k = g_iniW; for (i = 0; i < 20; ++i) g_mxNow -= 20, Tick(1); T(g_iniW == k && g_mhUi.px < 0.6f); g_mlNow = 0; Tick(2); T(g_iniW == k + 2 && !strcmp(g_iniKey, "PosY")); g_mhUi.px = 1; g_mxNow = g_myNow = 5; F8(2); Tick(5); T(Play());
    // ---- it cannot be drawn: closed and off after 2.5 s; not while another window is in front; a stall does not count
    Fresh(); F8(2); Tick(4); g_drawOk = 0; Tick(100); T(Up()); g_now += 60000; Tick(60); T(Up()); g_front = 0; Tick(400); T(Up()); g_front = 1; Tick(170); T(g_mhOff); Tick(3); T(Play() && !MfPauseReady()); g_mhSay[0] = 0; F8(2); T(!MfOpen() && strstr(g_mhSay, "restart")); k = g_mcTicks; Tick(5); T(g_mcTicks == k + 5);
    // ---- faults: in the page's rows, and between leaving and the leave call
    Fresh(); g_boom = 1; F8(1); Tick(4); T(g_mhOff && Play() && g_anom == 1); Fresh(); F8(2); Tick(4); T(Up()); g_boom = 2; Pad(1, 1); Tick(1); T(g_mhOff && !g_boom); Pad(1, 0); Tick(5); T(Play());
    // ---- the time between the request and the first call: a stall of 5 s is no reason
    Fresh(); g_keyVk[VK_F8] = 1; Tick(1); g_now += 5000; Tick(3); T(Up()); g_keyVk[VK_F8] = 0;
    // ---- v3.87 MERGE2A: the drawing module off ([HUD] StyleModule=0) = no menu at all; it goes off while the menu is up = closed at once, not after 2.5 s
    Fresh(); g_hstEnable = 0; T(!MfPauseReady()); k = g_leaves; g_mhSay[0] = 0; F8(3); Tick(80); T(!MfOpen() && Play() && g_leaves == k && strstr(g_mhSay, "StyleModule is 0") && !strstr(g_mhSay, "restart")); g_hstEnable = 1; T(MfPauseReady());
    Fresh(); k = g_live - g_liveLeft; F8(2); Tick(4); T(Up()); g_hstOff = 1; Tick(4); T(!MfOpen()); T(Play()); T(g_mhOff); T(g_live - g_liveLeft == k); g_hstOff = 0;
    // ---- the size: 0 = by the picture's height
    T(MfSizeNow(0, 480) == 125 && MfSizeNow(0, 719) == 125 && MfSizeNow(0, 720) == 100 && MfSizeNow(100, 480) == 100 && MfSizeNow(150, 1080) == 150);
    T(MfSizeSet(0) == 0 && MfSizeSet(-5) == 0 && MfSizeSet(1) == 100 && MfSizeSet(125) == 125 && MfSizeSet(999) == 150);
    // ---- the HUD page's sample: every style, charge and regen setting through its whole loop; nothing lost, no fault; Stock = words, no plus
    for (i = 0; i < HSS_N; ++i) for (l = 0; l < 3; ++l) {
        static int peak[3];
        Fresh(); g_mhUi.page = MFP_HUD, g_hudV[HUDR_STYLE] = i, g_hudV[HUDR_CHARGE] = l, g_hudV[HUDR_REGEN] = l, g_peakN = g_lostN = 0; F8(2); Tick(4); T(Up() && MfFocusPage() == MFP_HUD);
        Tick(700); T(Up() && !g_mhOff && !g_lostN && g_peakN < MF_VTX); peak[l] = g_peakN; if (l == 2) T(peak[0] == peak[1] && (i ? peak[2] < peak[0] - 60 : peak[2] == peak[0]));  // (Charge Ring Off takes the ring away; Stock has no plus)
        { MfGeo g; MhGeo(&g); T(g.sample.h > 0); }
    }
    g_hudV[HUDR_STYLE] = 1;
    { float h, c; int r, seen = 0; for (i = 0; i < 1000; ++i) { MfSampleAt((float)i * 0.01f, &h, &c, &r); T(h >= 0.5f && h <= 0.85f && c >= 0 && c <= 1); seen |= (c == 1) | (r != 0) << 1; } T(seen == 3); }
    StickHost();  // v3.102.0 STICK
    PvHost();  // v3.88 P: menupv_host.h
    TextHost();  // v3.91.2 MTEXT
    FlatWindow();  // v3.90 HUD
#ifdef MENU_HOST_REAL_LIVE
    // ---- both halves together: the world is drawn each frame; a device reset, a fault in the world's draw, the hidden key; each time play comes back whole
    Fresh(); k = g_worldN; F8(2); Tick(50); T(Up() && MfLive() && MfStands() && g_worldN > k + 40 && MfKeepRate());
    MfDeviceReset(); T(M(0x62BD08) == 0x62BCF0); k = g_worldN; Tick(20); T(Up() && g_worldN > k + 10); Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play());
    Fresh(); F8(2); Tick(6); T(Up() && M(0x62BD08) != 0x62BCF0); M(0xFD5A94) = 7; Tick(2); T(M(0x62BD08) == 0x62BCF0); M(0xFD5A94) = 0; Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play());      // another room under it
    Fresh(); F8(2); Tick(6); T(Up()); g_mhSt.st = MFS_OPEN; g_drawOk = 0; Tick(200); T(g_mhOff && Play()); g_drawOk = 1;                                                                       // the window cannot be drawn
    Fresh(); F8(2); Tick(6); T(Up()); g_faultStep = 5; Tick(2); T(Up() && g_mfLiveFault && M(0x62BD08) == 0x62BCF0 && M(0x12E3E2C) == 2 && !g_mhOff); Tick(50); T(Up()); Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play());  // the photo; the menu stays
    g_photoOnly = 1; Fresh(); k = g_steps; F8(2); Tick(30); T(Up() && g_steps == k && M(0x12E3E2C) == 2); Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play());                                       // from then on the photo from the start
    g_mfLiveFault = 0, g_mfKey = 0; Fresh(); F8(2); Tick(30); T(Up() && g_steps == k && MfKeepRate()); Pad(1, 1); Tick(1); Pad(1, 0); Tick(4); T(Play()); g_mfKey = 1, g_photoOnly = 0;             // LivePicture=0
    Fresh(); F8(2); Tick(6); T(Up() && M(0x62BD08) != 0x62BCF0); MfLiveGone(); T(M(0x62BD08) == 0x62BCF0 && LiveClean() == !MfOpen());                                                              // the dll goes with the menu open
    // ---- v3.87 M2B: every way in and out, over the living picture (l 0) and with LivePicture=0 (l 1): the lists, the words, the picture and the input are the game's again
    for (l = 0; l < 2; ++l) for (i = 0; i < 13; ++i) {
        static const char *const kWay[13] = { "Back on the pad (B)", "F8", "Esc", "right click", "Back held", "F10 and a stall, then B", "quit to the title", "a death", "a load", "a movie", "a room change", "a device loss", "a queued row" };
        const int pokes = g_pokes, bad0 = bad, live0 = g_seamLive, ask0 = g_seamAsk;
        Fresh(); g_mfKey = !l, g_photoOnly = l, g_mfLiveFault = 0; Keep();
        F8(2); Tick(20); T(Up() && MfLive() == !l && (g_seamLive > live0) == !l && g_seamAsk == ask0 + 1);
        if (l) T(g_pokes == pokes && Kept());
        k = g_draws; Tick(5); T(g_draws == k + 5);
        g_mhUi.focus = 1; { const float v = g_val[1]; Key(0xCD, 1), Tick(1), Key(0xCD, 0), Tick(2); T(g_val[1] != v); }   // it works: a value is changed
        switch (i) {
        case 0: Pad(1, 1), Tick(1), Pad(1, 0); break;
        case 1: g_keyVk[VK_F8] = 1, Tick(1), g_keyVk[VK_F8] = 0; break;
        case 2: Key(1, 1), Tick(1), Key(1, 0); break;
        case 3: M(0x5FF268 + 40) = 1, Tick(1), M(0x5FF268 + 40) = 0; break;
        case 4: Pad(8, 1), Tick(1), Pad(8, 0); break;
        case 5: g_keyVk[VK_F10] = 1, Tick(3); T(Up()); g_now += 8000, Tick(1); T(Up()); g_keyVk[VK_F10] = 0, Tick(3); T(Up()); Pad(1, 1), Tick(1), Pad(1, 0); break;  // (F10 has no part in it; Windows' menu key can hold the game's loop)
        case 6: M(0x1236D4C) = 3, Gone(0), Tick(2); T(!MfOpen()); M(0x1236D4C) = 6, G_Hud(); break;
        case 7: *(float *)0x10A0F28 = 0, Tick(3); T(Up()); Gone(0), Tick(2); T(!MfOpen()); *(float *)0x10A0F28 = 100, G_Hud(); break;  // (the world stands, so none begins; the game takes the overlay away)
        case 8: g_qsLoading = 1, Tick(1); T(Kept()); Gone(0), Tick(2); T(!MfOpen()); g_qsLoading = 0, G_Hud(); break;
        case 9: M(0xECB1B4) = 1, Gone(1), Tick(2); T(!MfOpen() && M(0xFD5C20) == 1); M(0xECB1B4) = 0, M(0xFD5C20) = 0, G_Hud(); break;
        case 10: M(0xFD5A94) = 7, Tick(1); T(Kept()); Tick(1); T(Up() && !MfLive()); Pad(1, 1), Tick(1), Pad(1, 0); break;
        case 11: MfDeviceReset(); T(Kept()); g_now += 3000, Tick(4); T(Up() && MfLive() == !l); Pad(1, 1), Tick(1), Pad(1, 0); break;
        case 12: MfCloseSoon(), Tick(1); break;
        }
        Tick(8); T(Kept()); T(!MfOpen() && !g_mhOff && LiveClean()); T(M(0x108000C) == -1); T(Play()); T(g_seenHeld && !g_mhMute.on);
        if (l) T(g_pokes == pokes); else T(((g_pokes - pokes) & 1) == 0);
        if (bad != bad0) printf("  ^ way out: %s, %s\n", kWay[i], l ? "LivePicture=0" : "living");
        M(0xFD5A94) = 0;
    }
    // ---- a failed check of the living picture = exactly LivePicture=0: no byte written, the menu opens over the photo, works and closes, one log line however often
    for (i = 0; i < 7; ++i) {
        DWORD *const w = i == 0 ? (DWORD *)0x62BC78 : i == 1 ? (DWORD *)0x62BC9C : i == 2 ? (DWORD *)0x62BCF4 : i == 3 ? (DWORD *)0x55A184 : i == 4 ? (DWORD *)0x62BD08 : i == 5 ? (DWORD *)&g_dofOn : (DWORD *)&g_spInstalled;
        const DWORD old = *w, pokes = g_pokes; const int said = g_photoSaid;
        Fresh(); g_mfKey = 1, g_photoOnly = 1, g_mfWhySaid = 0; *w = i == 3 ? old ^ 0x01000000 : i > 4 ? 0 : 0x401000; Keep();
        for (l = 0; l < 3; ++l) { F8(2); Tick(20); T(Up() && !MfLive() && !MfStands() && M(0x12E3E2C) == 2 && Kept()); k = g_steps; Key(0xD0, 1), Tick(2), Key(0xD0, 0), Tick(10); T(g_steps == k); Pad(1, 1); Tick(1); Pad(1, 0); Tick(8); T(!MfOpen() && !M(0x107BF54) && !M(0xFD5C20) && Kept()); }
        T(g_pokes == (int)pokes && g_photoSaid == said + 1); *w = old;
    }
    // ... and a fault in the living picture: the pointer goes back in the same frame, one anomaly line, then the photo as above for the session
    Fresh(); Keep(); g_photoOnly = 0, g_mfFaultSaid = 0, g_mfWhySaid = 0; F8(2); Tick(6); T(Up() && MfLive() && !Kept()); k = g_anom; g_faultStep = 3; Tick(1); T(Kept() && g_mfLiveFault && g_anom == k + 1); g_photoOnly = 1; { const int pokes = g_pokes; Tick(20); Pad(1, 1); Tick(1); Pad(1, 0); Tick(8); T(Play());
      for (l = 0; l < 3; ++l) { F8(2); Tick(20); T(Up() && !MfLive()); Pad(1, 1); Tick(1); Pad(1, 0); Tick(8); T(Play()); } T(g_pokes == pokes && Kept() && g_anom == k + 1); }
    g_mfLiveFault = 0, g_photoOnly = 0;
    T(g_seamAsk > 30 && g_seamPhoto > 100 && g_seamLive > 200);
#endif
    HersHost();                                // v3.115.0 X2
    T(g_preReads > 0);  // v3.107.0 MENU: opening the menu reads the own presets
    printf("menu_host_test: %d checks, %d bad\n", n, bad);
    return bad != 0;
}
