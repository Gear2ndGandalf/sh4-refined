// menuflow_test.c: v3.88 M: what the player chose in the floating menu stays chosen. The WHOLE mod is compiled in: the real rows (menurows.inc), the real
// controller (menu_sim.h), the real frame of the open menu (menu.inc MhFrameC) and the real ini polls (gameplay.inc, items.inc, camera.inc), against a
// SH4Refined.ini in memory (with a write time of its own) and a clock of its own. The game's memory is a blank block (code = ret), as in menurows_test.c;
// the game is never touched. Beside it runs a plain model: one number a row, changed only by what the player does.
//   1 the points of the user's report one by one   2 a long random run at 30, 60, 120 and 180 fps
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static double g_clkD = 1000000.0;
static DWORD WINAPI TestTick(void) { return (DWORD)g_clkD; }
static HWND WINAPI TestFg(void) { return (HWND)(ULONG_PTR)1; }
// ---- SH4Refined.ini in memory
typedef struct { char key[96], val[160]; } IniLine;
#define INI_N 8192
static IniLine g_ini[INI_N];
static unsigned g_iniT = 1; static int g_iniWrites;
static IniLine *IniFind(const char *s, const char *k, int make)
{
    char t[96]; unsigned h = 5381, i;
    if (!s || !k) return NULL;
    _snprintf_s(t, sizeof t, _TRUNCATE, "%s/%s", s, k);
    for (i = 0; t[i]; ++i) h = h * 33 + (unsigned char)tolower((unsigned char)t[i]);
    for (i = h % INI_N; g_ini[i].key[0]; i = (i + 1) % INI_N) if (!_stricmp(g_ini[i].key, t)) return &g_ini[i];
    if (!make) return NULL;
    strcpy_s(g_ini[i].key, sizeof g_ini[i].key, t);
    return &g_ini[i];
}
static int g_testRo;  // 1 = the ini is write-protected
static BOOL WINAPI TestWpps(const char *s, const char *k, const char *v, const char *p)
{
    IniLine *l;
    if (g_testRo) return SetLastError(ERROR_ACCESS_DENIED), FALSE;
    (void)p; ++g_iniWrites; ++g_iniT;
    l = IniFind(s, k, v != NULL);
    if (l) { if (v) strncpy_s(l->val, sizeof l->val, v, _TRUNCATE); else strcpy_s(l->val, sizeof l->val, "\x7F"); }
    return TRUE;
}
static DWORD WINAPI TestGpps(const char *s, const char *k, const char *d, char *o, DWORD n, const char *p)
{
    const IniLine *l = IniFind(s, k, 0);
    (void)p; strncpy_s(o, n, l && l->val[0] != '\x7F' ? l->val : d ? d : "", _TRUNCATE);
    return (DWORD)strlen(o);
}
static UINT WINAPI TestGppi(const char *s, const char *k, INT d, const char *p) { const IniLine *l = IniFind(s, k, 0); (void)p; return l && l->val[0] != '\x7F' ? (UINT)atoi(l->val) : (UINT)d; }
static DWORD WINAPI TestGpsec(const char *s, char *o, DWORD n, const char *p) { (void)s; (void)p; if (n > 1) o[0] = o[1] = 0; return 0; }
static BOOL WINAPI TestAttr(const char *p, GET_FILEEX_INFO_LEVELS l, void *o)
{
    WIN32_FILE_ATTRIBUTE_DATA *a = (WIN32_FILE_ATTRIBUTE_DATA *)o;
    if (strcmp(p, "X:\\none\\SH4Refined.ini")) return GetFileAttributesExA(p, l, o);
    memset(a, 0, sizeof *a), a->ftLastWriteTime.dwLowDateTime = g_iniT, a->ftLastWriteTime.dwHighDateTime = 1;
    return TRUE;
}
#define GetTickCount TestTick
#define GetForegroundWindow TestFg
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#undef GetPrivateProfileIntA
#undef GetPrivateProfileSectionA
#undef GetFileAttributesExA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#define GetPrivateProfileIntA TestGppi
#define GetPrivateProfileSectionA TestGpsec
#define GetFileAttributesExA TestAttr
#ifndef SRC
#define SRC "../src/sh4windowmod.c"
#endif
#include SRC

static int g_n, g_bad;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad <= 40) { printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
#define W 2560
#define H 1440
static MfUi *const U = &g_mhUi;
static MfGeo G;
static float g_fps = 60, g_mx, g_my;
static unsigned g_camT;

static int Eq(float a, float b) { return fabsf(a - b) < 1e-4f; }  // (a value that went through the text in the file)
static int IsValueRow(const MfRow *r) { return r->get && r->set && r->kind != MF_ITEM && r->kind != MF_ACTION && r->kind != MF_HEAD; }
static float Shown(int i) { return MfUiVal(U, g_mhPage.rows[i], i); }
static const char *Name(int i) { return i >= 0 && i < g_mhPage.n ? g_mhPage.rows[i]->label : "-"; }
// ---- the model: what the player chose last on this page
static float g_want[MF_MAXROWS];
static int g_undone, g_other;
static void Learn(void) { int i; for (i = 0; i < g_mhPage.n; ++i) if (IsValueRow(g_mhPage.rows[i])) g_want[i] = Shown(i); }
// v3.91 LOOK: only two things may move another row: HUD Look moves the seven rows it stands in for (to the look's own values, but for Own), and one of
// the seven, set by hand, moves HUD Look
static int HudOf(int i) { const MfRow *r = i >= 0 && i < g_mhPage.n ? g_mhPage.rows[i] : NULL; return r && r->get == MrGet && r->arg >> 8 == MOG_HUD ? r->arg & 0xFF : -1; }
static int ByLook(int but, int i)
{
    const int b = HudOf(but), h = HudOf(i), at = h >= 0 ? HudLookAt(h) : -1, look = HudRowGet(HUDR_LOOK);
    if ((b == HUDR_STYLE || b == HUDR_LOOK) && h >= 0 && HudSetTwin(h) >= 0)  // v4.7.0 HDBAR: to or from Stock: the seven rows show the other set of values, as it is kept
        return fabsf(Shown(i) - MrHudShown(HudRowUi(h), HudRowGet(HudRowUi(h)))) < 1e-3f && (b == HUDR_STYLE || at < 0 || look == HUDL_OWN || HudRowGet(h) == kHudLook[look][at]);
    if (b == HUDR_LOOK && at >= 0) return look == HUDL_OWN || HudRowGet(h) == kHudLook[look][at];
    return b >= 0 && HudLookAt(b) >= 0 && h == HUDR_LOOK;
}
static void Same(int but, const char *when)  // every row shows what was chosen last
{
    int i;
    for (i = 0; i < g_mhPage.n; ++i) {
        const MfRow *r = g_mhPage.rows[i];
        if (i == but || !IsValueRow(r)) continue;
        ++g_n;
        if (Eq(Shown(i), g_want[i])) continue;
        if (ByLook(but, i)) { g_want[i] = Shown(i); continue; }
        ++g_undone, ++g_bad;
        if (g_undone <= 12) printf("BAD %.0f fps, t %.0f: %s (page %d) went from %g to %g by itself (%s)\n", g_fps, g_clkD, r->label, U->page, g_want[i], Shown(i), when);
        g_want[i] = Shown(i);
    }
}
static int g_acted;  // MFE_ACT rows are not run here
// ---- what may only take force when the menu has closed ("When you close the menu")
typedef struct { int fps, user, dp, echo, echoN, ai, lens; } Force;
static Force g_force;
static Force InForce(void) { Force f; f.fps = (int)g_fpsSel, f.user = (int)g_fpsUser, f.dp = (int)g_dpLevel, f.echo = (int)g_echoMode, f.echoN = (int)g_echoCountV, f.ai = (int)g_aiLevel, f.lens = (int)g_pp[PPE_LENS]; return f; }
static int g_early;
static void Frame(unsigned live, unsigned press, int wheel)  // one tick of the open menu, then what else runs in the tick: the polls
{
    const float mx = g_mx, my = g_my;
    g_clkD += 1000.0 / g_fps;
    g_mhIn.live = live, g_mhIn.press |= press, g_mhIn.wheel += wheel;
    g_mhIn.moved |= mx != g_mhIn.mx || my != g_mhIn.my, g_mhIn.mx = mx, g_mhIn.my = my, g_mhIn.mouse = 1;
    MhFrameC();
    MhGeo(&G);
    if (TestTick() - g_camT >= 1000) g_camT = TestTick(), CamPoll();
    SpIniPoll();  // (GpIniPoll in it)
    { const Force f = InForce(); ++g_n; if (memcmp(&f, &g_force, sizeof f)) { ++g_bad; if (++g_early <= 12) printf("BAD %.0f fps, t %.0f: in force while the menu is open: %d,%d,%d,%d,%d,%d,%d, was %d,%d,%d,%d,%d,%d,%d\n", g_fps, g_clkD,
        f.fps, f.user, f.dp, f.echo, f.echoN, f.ai, f.lens, g_force.fps, g_force.user, g_force.dp, g_force.echo, g_force.echoN, g_force.ai, g_force.lens); g_force = f; } }
}
static void Wait(int ms) { const double t = g_clkD + ms; while (g_clkD < t) { Frame(0, 0, 0); Same(-1, "waiting"); } }
static void Hold(unsigned c, int ms) { const double t = g_clkD + ms; while (g_clkD < t) { Frame(c, 0, 0); Same(-1, "a button held"); } }
static void At(float x, float y) { g_mx = x, g_my = y; }
static void Page(int p) { At(G.rail.x + 20 * G.u, G.rail.y + (12 + MfTabPitch(&G) * ((float)p + 0.5f)) * G.u); Frame(MFB(MFI_ML), MFB(MFI_ML), 0); CK(U->page == p, "page %d for %d", U->page, p); Learn(); Frame(0, 0, 0); Same(-1, "a page opened"); }
static int Row(const char *l) { int i; for (i = 0; i < g_mhPage.n; ++i) if (!strcmp(g_mhPage.rows[i]->label, l)) return i; CK(0, "no row %s", l); return 0; }
static void See(int i) { U->focus = i; MfUiShow(U, &g_mhPage, &G); }
static int Seen(int i) { return i < g_mhPage.nDial || (i - g_mhPage.nDial >= U->scroll && i - g_mhPage.nDial < U->scroll + G.vis); }
static const char *IniOf(int i, char *b, size_t n)  // the row's text in the file
{
    const char *s, *k;
    b[0] = 0;
    if (g_mhPage.rows[i]->get == MrGet && MrKey(g_mhPage.rows[i]->arg, &s, &k)) TestGpps(s, k, "", b, (DWORD)n, "");
    return b;
}
static int Row(const char *l);
static void Reopen(const char *when);
static void InFile(int i)  // ... and it means the row's value
{
    const MfRow *r = g_mhPage.rows[i];
    char b[160];
    if (r->get != MrGet || r->arg == MO_FSTR || r->arg == MO_VIB || r->arg == CAMO(CAMK_SIDE)) return;
    IniOf(i, b, sizeof b);
    if (!b[0]) return;
    if (HudOf(i) >= 0 && HudRowGet(HUDR_LOOK) != HUDL_OWN && HudLookAt(HudOf(i)) >= 0) {  // v3.91 LOOK: a look is drawn, the file keeps the player's own
        CK(!strcmp(b, HudRowWord(HudOf(i), g_hstMix.own[HudOf(i)])), "%s: the file says %s, the player's own is %s", r->label, b, HudRowWord(HudOf(i), g_hstMix.own[HudOf(i)]));
        return;
    }
    CK(fabsf(MrFromIni(r->arg, b) - Shown(i)) < 1e-3f, "%s: the file says %s, the row %g", r->label, b, Shown(i));
}
// ---- what the player does; the model says what must stand then
static float Wrap(int v, int n) { return (float)(((v % n) + n) % n); }
static float Snap(const MfRow *r, float v)
{
    const float st = r->step > 0 ? r->step : (r->hi - r->lo) / 100;
    v = v < r->lo ? r->lo : v > r->hi ? r->hi : v;
    v = r->lo + st * floorf((v - r->lo) / st + 0.5f);
    return v < r->lo ? r->lo : v > r->hi ? r->hi : v;
}
static int g_dep[256], g_depN;  // rows that another row's change moved (Filter Strength follows a special filter, ...)
static void Did(int row, float to, const char *what)  // the acted row stands at `to`, every other one where it was
{
    if (row >= 0 && IsValueRow(g_mhPage.rows[row])) {
        ++g_n;
        if (fabsf(Shown(row) - to) > 1e-3f) { ++g_bad; if (++g_other <= 12) printf("BAD %.0f fps, t %.0f: %s: %s: %g for %g (was %g)\n", g_fps, g_clkD, Name(row), what, Shown(row), to, g_want[row]); }
        g_want[row] = Shown(row);
    }
    { int i, k; for (i = 0; i < g_mhPage.n; ++i) { const MfRow *r = g_mhPage.rows[i]; if (i == row || !IsValueRow(r) || Eq(Shown(i), g_want[i])) continue;
        if (row >= 0 && r->get == MrGet && (r->arg == MO_FSTR || r->arg == MO_FILTER || (r->arg == MO(MOG_FOG, 2) && g_mhPage.rows[row]->arg == MO(MOG_FOG, 0)))) { for (k = 0; k < g_depN && g_dep[k] != r->arg; ++k) {} if (k == g_depN && k < 256) g_dep[g_depN++] = r->arg; g_want[i] = Shown(i); } } }
    Same(row, what);
}
static float Next(int i, int dir)  // a press on a choice, a switch, a dial or a bar
{
    const MfRow *r = g_mhPage.rows[i]; const float v = g_want[i];
    if (MfRowWhy(r)) return v;
    if (r->kind == MF_CHOICE) return Wrap((int)floorf(v + 0.5f) + dir, r->count);
    if (r->kind == MF_SWITCH) return dir > 0 ? 1.0f : 0.0f;
    return Snap(r, Snap(r, v) + (r->step > 0 ? r->step : (r->hi - r->lo) / 100) * (float)dir);
}
static float Other(int i) { const MfRow *r = g_mhPage.rows[i]; return r->kind == MF_SWITCH && !MfRowWhy(r) ? (g_want[i] > 0.5f ? 0.0f : 1.0f) : r->kind == MF_SWITCH ? g_want[i] : Next(i, 1); }
static void Press(float x, float y, int row, float to, const char *what) { At(x, y); Frame(0, 0, 0); Same(-1, "the pointer moves"); Frame(MFB(MFI_ML), MFB(MFI_ML), 0); Did(row, to, what); Hold(MFB(MFI_ML), 60); Frame(0, 0, 0); Same(-1, "let go"); }
static void Key(int bit, int row, float to, const char *what) { Frame(MFB(bit), MFB(bit), 0); Did(row, to, what); Hold(MFB(bit), 60); Frame(0, 0, 0); Same(-1, "a key let go"); }
static void RowAt(int i, float part, float *x, float *y, float *back)  // part of the value's box: 0..1; -1 = the label; back = the left arrow's right end
{
    MfBox b; MfPickBox(&G, i - g_mhPage.nDial - U->scroll, &b);
    *back = b.x + 24.0f * G.u, *x = part < 0 ? G.rows.x + 30.0f * G.u : b.x + part * b.w, *y = b.y + 0.5f * b.h;
}
static unsigned g_rnd = 1;
static int Rnd(int n) { g_rnd = g_rnd * 1103515245u + 12345u; return (int)((g_rnd >> 16) % (unsigned)n); }

static const char *const kWait[6] = { "Frame Rate", "Death Presence", "Echo Doubles", "Echo Count", "After Shock", "Otherworld Lens" };
static const int kWaitPage[6] = { MFP_SETTINGS, MFP_COMBAT, MFP_COMBAT, MFP_COMBAT, MFP_COMBAT, MFP_PICTURE };  // v3.91 TABS
static int WaitLive(int k) { return k == 0 ? (int)g_fpsSel : k == 1 ? (int)g_dpLevel : k == 2 ? (int)g_echoMode : k == 3 ? (int)g_echoCountV : k == 4 ? (int)g_aiLevel : (int)g_pp[PPE_LENS]; }
static float RowVal(int page, const char *l) { int i; for (i = 0; i < g_mrCount[page]; ++i) { const MfRow *r = &g_mrDef[g_mrFirst[page] + i]; if (!strcmp(r->label, l)) return r->get(r->arg); } CK(0, "no row %s", l); return 0; }
static void Reopen(const char *when)  // close, some ticks of play with the polls, open again on the same page
{
    float shown[6]; int k, f; const Force was = InForce();
    MfUiDrop(U, TestTick()); for (k = 0; k < 6; ++k) shown[k] = RowVal(kWaitPage[k], kWait[k]);
    MfStLeave(&g_mhSt); CK(MfOpen(), "leaving"); { const Force n = InForce(); CK(!memcmp(&n, &was, sizeof n), "%s: in force before the menu has gone", when); }
    for (f = 0; f < 90; ++f) { g_clkD += 1000.0 / g_fps; MfTick(); if (f > 2 && TestTick() - g_camT >= 1000) g_camT = TestTick(), CamPoll(); SpIniPoll(); }
    CK(!MfOpen(), "%s: still open", when);
    for (k = 0; k < 6; ++k) CK((float)WaitLive(k) == shown[k] && RowVal(kWaitPage[k], kWait[k]) == shown[k], "%s: %s after the closing: in force %d, shown %g, chosen %g", when, kWait[k], WaitLive(k), RowVal(kWaitPage[k], kWait[k]), shown[k]);
    CK((int)g_fpsUser == kFps[(int)shown[0]] || g_fpsSel == was.fps, "%s: the rate %d for %d", when, (int)g_fpsUser, kFps[(int)shown[0]]);
    MfStTaken(&g_mhSt, 1, TestTick()); MhBegin(TestTick()); g_force = InForce(); MhGeo(&G); Frame(0, 0, 0); Learn(); Wait(1200);
}

// ================================================================ 1. the user's points
static void Cycle(int page, const char *label)  // points 2, 3, 10: 60 clicks on the right arrow, 150 .. 1100 ms apart
{
    int i, k; float x, y, back; const int was = g_undone + g_other;
    Page(page), i = Row(label), See(i), RowAt(i, 0.95f, &x, &y, &back);
    for (k = 0; k < 60; ++k) {  // (a dial or a bar has no arrows: the keys, up and then down)
        if (MfIsValue(g_mhKind[i])) { const int d = k < 30 ? 1 : -1; Key(d > 0 ? MFI_KR : MFI_KL, i, Next(i, d), "left / right"); }
        else Press(x, y, i, Next(i, 1), "the right arrow");
        Wait(150 + Rnd(950));
    }
    Wait(800); InFile(i);
    printf("  %-12s 60 steps: %d undone or wrong\n", label, g_undone + g_other - was);
}
static void Hand(void)  // SH4Refined.ini changed by hand
{
    int i, k;
    Page(MFP_ENEMIES), i = Row("Pursuit"), See(i); Wait(1500);
    // the menu closed: read within a second
    for (k = 0; k < 2; ++k) {
        const char *const to = k ? "Normal" : "Relentless"; const int st = g_mhSt.st; int f;
        g_mhSt.st = MFS_CLOSED, U->edit.dirty = 1;  // (dirty: after a fault of the menu it can stand: the polls must not wait for ever)
        TestWpps("Gameplay", "EnemyPursuit", to, ""), TestWpps("Camera", "Side", k ? "0" : "75", ""), TestWpps("Items", "Shine", k ? "1" : "0", "");
        for (f = 0; f < 70; ++f) { g_clkD += 1000.0 / 60; if (TestTick() - g_camT >= 1000) g_camT = TestTick(), CamPoll(); SpIniPoll(); }
        CK(!strcmp(kEfPursuitName[g_enmPursuit], to) && g_camRaw[CAMK_SIDE] == (k ? 0.0f : 75.0f) && g_sparkleOn == k, "by hand, the menu closed: %s, %g, %d", kEfPursuitName[g_enmPursuit], g_camRaw[CAMK_SIDE], (int)g_sparkleOn);
        g_mhSt.st = st, U->edit.dirty = 0;
    }
    // the menu open, nothing pending: read too
    Learn(); TestWpps("Gameplay", "EnemyPursuit", "Relentless", ""); { int f; for (f = 0; f < 70; ++f) Frame(0, 0, 0); }
    CK(!strcmp(kEfPursuitName[g_enmPursuit], "Relentless"), "by hand, the menu open: %s", kEfPursuitName[g_enmPursuit]);
    Learn();
    // while a change waits: another key is read after the save, the row's own key keeps the player's choice
    Page(MFP_CAMERA), i = Row("Side"), See(i); Wait(1500);
    { const float to = Next(i, 1); char b[64]; Key(MFI_KR, i, to, "a step"); TestWpps("Camera", "Side", "-150", ""), TestWpps("Gameplay", "EnemyPursuit", "Normal", "");
      Wait(1900); IniOf(i, b, sizeof b); CK(!MfRowWhy(g_mhPage.rows[i]) && Shown(i) == to && atof(b) == g_camRaw[CAMK_SIDE], "the row's own key by hand: %g, file %s", Shown(i), b); }
    CK(!strcmp(kEfPursuitName[g_enmPursuit], "Normal"), "another key by hand while a change waited: %s", kEfPursuitName[g_enmPursuit]);
}
static void Rate(void)  // point 13, and Her Weapon beside it
{
    int i, k; float x, y, back; BYTE *her = (BYTE *)0x1300000;
    Page(MFP_SETTINGS), i = Row("Frame Rate"), See(i), RowAt(i, 0.5f, &x, &y, &back);
    CK(g_mhPage.rows[i]->count == 4, "Frame Rate: %d values", g_mhPage.rows[i]->count);
    CK(!strcmp(g_mhPage.rows[i]->help, "More is smoother. Above 60 needs a fast PC."), "%s", g_mhPage.rows[i]->help);
    for (k = 0; k < 5; ++k) { const float to = Next(i, 1); Press(x, y, i, to, "the word"); Wait(k & 1 ? 900 : 200); if (k & 1) { InFile(i); CK(g_fpsSel == g_force.fps, "Frame Rate in force: %d with the menu open", (int)g_fpsSel); } }
    Wait(900); InFile(i);
    { const float v = g_want[i]; Reopen("Frame Rate"); CK((float)g_fpsSel == v && (int)g_fpsUser == kFps[(int)v], "Frame Rate at the end: %d, %d for %g", (int)g_fpsSel, (int)g_fpsUser, v); }
    // Eileen is here and free: the function that asks for her, her task and her work block
    memcpy((void *)0x449DD0, "\xB8\x01\x00\x00\x00\xC3", 6); *(BYTE **)0xFCE6B4 = her; *(BYTE **)(her + 0x408) = her + 0x1000; *(short *)(her + 0x1290) = 1;
    Page(MFP_EILEEN), i = Row("Her Weapon"), See(i), RowAt(i, 0.95f, &x, &y, &back);
    CK(!MfRowWhy(g_mhPage.rows[i]) && Shown(i) == 1, "Her Weapon: %s, %g", MfRowWhy(g_mhPage.rows[i]) ? MfRowWhy(g_mhPage.rows[i]) : "free", Shown(i));
    for (k = 0; k < 2; ++k) { Press(x, y, i, Next(i, 1), "the right arrow"); Hold(0, 200); }
    CK(Shown(i) == 3 && U->edit.dirty && her[0x1314] == 0, "Her Weapon: shows %g, order given %d", Shown(i), her[0x1314]);
    { int f; for (f = 0; f < 60; ++f) Frame(0, 0, 0); }  // (the save is copied first; in this empty game that can be refused, and then nothing is ordered)
    CK(her[0x1314] == 1 ? *(short *)(her + 0x1292) == 3 : Shown(i) == 1, "Her Weapon: order %d, %d, shows %g", her[0x1314], *(short *)(her + 0x1292), Shown(i));
    *(DWORD *)0x449DD0 = 0xC3C3C3C3; *(BYTE **)0xFCE6B4 = NULL;
}
static void Mouse(void)
{
    static const float kPart[] = { 0.12f, 0.3f, 0.45f, 0.49f, 0.51f, 0.6f, 0.8f, 0.97f, -1.0f };
    int i, k, n, j; float x, y, back, cx, cy, r; const int kPage[3] = { MFP_HUD, MFP_PICTURE, MFP_CAMERA };
    Page(MFP_ENEMIES), i = Row("Pursuit"), See(i);
    for (k = 0; k < (int)(sizeof kPart / sizeof kPart[0]); ++k) { RowAt(i, kPart[k], &x, &y, &back); Press(x, y, i, Next(i, 1), "anywhere on the row but the left arrow"); Wait(100); }
    for (k = 0; k < 4; ++k) { RowAt(i, 0, &x, &y, &back); Press(x + (2 + 6 * (float)k) * G.u, y, i, Next(i, -1), "the left arrow"); Wait(100); }
    // the wheel over the rows scrolls and changes nothing, slowly and fast, over a word, a bar, a switch, a label
    for (k = 0; k < 3; ++k) for (j = -1; j < 4; ++j) {
        MfBox b;
        Page(kPage[k]); U->scroll = 0; MfPickBox(&G, 2, &b); n = g_mhPage.n - g_mhPage.nDial;
        At(j < 0 ? G.rows.x + 20 : b.x + (0.1f + 0.25f * (float)j) * b.w, b.y + 0.5f * b.h);
        Frame(0, 0, 0); Same(-1, "the pointer moves");
        for (i = 0; i < 24; ++i) { Frame(0, 0, -1); Did(-1, 0, "the wheel over the rows"); Hold(0, j & 1 ? 30 : 450); }
        CK(U->scroll == n - G.vis, "page %d: 24 notches down scrolled to %d of %d", kPage[k], U->scroll, n - G.vis);
        for (i = 0; i < 40; ++i) { Frame(0, 0, 1); Did(-1, 0, "the wheel over the rows"); } CK(!U->scroll, "back up");
    }
    // over a dial it turns the dial, up = more
    Page(MFP_CAMERA); MfDialAt(&G, 0, g_mhPage.nDial, &cx, &cy, &r); At(cx + 3, cy - 0.8f * r);
    for (k = 0; k < 6; ++k) { const float to = Next(0, k < 4 ? 1 : -1); Frame(0, 0, k < 4 ? 1 : -1); Did(0, to, "the wheel over a dial"); Hold(0, 100); } CK(!U->scroll, "a dial scrolled the page");
    // a press of the wheel does nothing, short or long; Del still sets a row back
    Page(MFP_HUD), i = Row("Health Colour"), See(i), RowAt(i, 0.5f, &x, &y, &back); Press(x, y, i, Next(i, 1), "the word"); if (g_want[i] == g_mhPage.rows[i]->def) Press(x, y, i, Next(i, 1), "the word");
    for (k = 0; k < 2; ++k) { Frame(MFB(MFI_MM), MFB(MFI_MM), 0); Did(-1, 0, "the wheel pressed"); Hold(MFB(MFI_MM), k ? 700 : 80); CK(!U->hide, "a press of the wheel hid the window"); Frame(0, 0, 0); Did(-1, 0, "the wheel let go"); }
    Key(MFI_DEL, i, g_mhPage.rows[i]->def, "Del");
    // a click on a dial's number leaves it; from there it can still be turned
    Page(MFP_HENRY); i = Row("Damage Dealt"); if (MfRowWhy(g_mhPage.rows[i])) i = Row("Damage Taken"); MfDialAt(&G, i, g_mhPage.nDial, &cx, &cy, &r);
    CK(g_mhKind[i] == MF_DIAL && !MfRowWhy(g_mhPage.rows[i]), "%s cannot be turned here", Name(i));
    for (k = 0; k < 6; ++k) { static const float dx[6] = { 6, -6, 0, 10, 20, -30 }, dy[6] = { 4, 4, -8, -10, 20, 3 }; Press(cx + dx[k], cy + dy[k], i, g_want[i], "a click on the number"); Wait(700 * (k & 1)); }
    { const MfRow *row = g_mhPage.rows[i]; At(cx, cy); Frame(0, 0, 0); Frame(MFB(MFI_ML), MFB(MFI_ML), 0); Did(i, g_want[i], "the number pressed"); At(cx, cy - 0.9f * r); Frame(MFB(MFI_ML), 0, 0); Did(i, Snap(row, 0.5f * (row->lo + row->hi)), "turned from the number to the top"); Frame(0, 0, 0); Same(-1, "let go"); }
    // the scroll bar: the chosen row stays in sight, Enter acts on it
    Page(MFP_PICTURE); See(g_mhPage.nDial); At(G.bar.x + 1, G.bar.y + 2); Frame(0, 0, 0); Frame(MFB(MFI_ML), MFB(MFI_ML), 0); At(G.bar.x + 1, G.bar.y + G.bar.h + 50); Frame(MFB(MFI_ML), 0, 0); Frame(0, 0, 0);
    CK(U->scroll == g_mhPage.n - g_mhPage.nDial - G.vis && Seen(U->focus), "the scroll bar at the end: scroll %d, the chosen row %d (%s) %s", U->scroll, U->focus, Name(U->focus), Seen(U->focus) ? "in sight" : "out of sight");
    Same(-1, "the scroll bar"); if (IsValueRow(g_mhPage.rows[U->focus])) Key(MFI_ENTER, U->focus, Other(U->focus), "Enter after the scroll bar");
}
static void List(void)  // the give list: its first line under a heading at the top of the part shown, clicked again and again at one place
{
    int i, k, idx; float x, y; MfBox b;
    Page(MFP_ITEMS); for (i = g_mhPage.nDial; g_mhKind[i] != MF_ITEM; ++i) {}
    U->focus = i, U->scroll = i - g_mhPage.nDial; MfRowBox(&G, 0, &b), x = b.x + 30, y = b.y + 0.5f * b.h;
    for (k = 0; k < 4; ++k) {
        int j;
        for (j = 0; j < g_mrItems; ++j) g_mrItem[j].why = NULL;  // (nothing can be given in this empty game; what the click means is what counts)
        MfHit(&G, g_mhPage.nDial, g_mhPage.n - g_mhPage.nDial, U->scroll, g_mhKind + g_mhPage.nDial, x, y, &idx);
        CK(idx == i, "click %d at one place: the line there is %s", k + 1, Name(idx));
        U->act = -1; Press(x, y, -1, 0, "a click in the list"); CK(U->act == i, "click %d at one place: %s not given", k + 1, Name(i));
        MfPageBuild(U->page), MhLoad(0), MfUiFit(U, &g_mhPage, &G);  // as menu.inc MhFrameC after a thing was given
        g_mhCloseSoon = 0; Hold(0, 400);
    }
    MrBuildItems();
}
static void Custom(void)  // a Side of the ini that is none of the words stays reachable while the page is open
{
    int i, k; float x, y, back;
    TestWpps("Camera", "Side", "-60", ""); { int f; for (f = 0; f < 80; ++f) Frame(0, 0, 0); }
    Page(MFP_CAMERA), i = Row("Side"), See(i), RowAt(i, 0.95f, &x, &y, &back);
    CK(g_mhPage.rows[i]->count == 14 && Shown(i) == 13, "Side -60: %d words, %g", g_mhPage.rows[i]->count, Shown(i));
    Press(x, y, i, 0, "from Custom to the first word"); Wait(900); CK(g_mhPage.rows[i]->count == 14, "Custom has gone after a step: %d words", g_mhPage.rows[i]->count);
    for (k = 0; k < 13; ++k) Press(x, y, i, Next(i, 1), "a step"); CK(g_camRaw[CAMK_SIDE] == -60, "back at Custom: %g", g_camRaw[CAMK_SIDE]);
    Press(x, y, i, 0, "a step"); for (k = 0; k < 6; ++k) Press(x, y, i, Next(i, 1), "a step"); Wait(900);
    Page(MFP_HUD), Page(MFP_CAMERA); CK(g_mhPage.rows[i]->count == 13, "Custom stays after the page was left");
}

static void OnClose(void)  // each of the six: 5 steps, saved at once, in force only after the closing; Echo Count can be used as soon as Echo Doubles is chosen
{
    int k, n, i; float x, y, back;
    for (k = 0; k < 6; ++k) {
        Page(kWaitPage[k]); i = Row(kWait[k]); See(i); RowAt(i, 0.95f, &x, &y, &back);
        CK(!MfRowWhy(g_mhPage.rows[i]) && g_mhPage.rows[i]->when == MF_ONCLOSE, "%s: %s, when %d", kWait[k], MfRowWhy(g_mhPage.rows[i]) ? MfRowWhy(g_mhPage.rows[i]) : "free", g_mhPage.rows[i]->when);
        for (n = 0; n < 5; ++n) { if (g_mhKind[i] == MF_SWITCH) Press(x, y, i, Other(i), "the switch"); else Press(x, y, i, Next(i, 1), "a step"); Wait(1300); InFile(i); }
        if (k == 2 && Shown(i) == 0) Press(x, y, i, 1, "a step"), Wait(800);
        if (k != 2) Reopen(kWait[k]);  // (Echo Count is on the same page: chosen while Echo Doubles still waits)
    }
}
static void Cycles(void)  // every word that a row offers can be entered by slow clicks on the word alone, and the row comes round; without and with the shoulder camera
{
    int cam, p, i, k, n; float x, y, back; int rows = 0;
    for (cam = 0; cam < 2; ++cam) {
        Page(MFP_CAMERA); i = Row("Shoulder Camera"); See(i); if (Shown(i) != (float)cam) RowAt(i, 0.95f, &x, &y, &back), Press(x, y, i, (float)cam, "the shoulder camera"); Wait(800);
        CK(CamOtsOn() == cam, "the shoulder camera: %d", CamOtsOn());
        FogSetRow(0, cam ? FTY_CUSTOM : FTY_MIST, 1);  // v3.89 FB: every word of the fog rows too: a kind of fog's, then Custom's
        for (p = 0; p < MFP_N; ++p) {
            Page(p);
            for (i = g_mhPage.nDial; i < g_mhPage.n; ++i) {
                const MfRow *r = g_mhPage.rows[i]; unsigned seen = 0;
                if (r->kind != MF_CHOICE || MfRowWhy(r) || (r->flags & MFR_ASK) || r->arg == MO_HERWEAPON) continue;
                See(i); RowAt(i, 0.5f, &x, &y, &back); n = r->count; ++rows;
                for (k = 0; k < n; ++k) { Press(x, y, i, Next(i, 1), "a slow click on the word"); Wait(800); seen |= 1u << (int)Shown(i); if (r->arg == MO_WORLD || r->arg == MO_MENUSIZE) See(i), RowAt(i, 0.5f, &x, &y, &back); }  /* v3.91 ROWS: Menu Size moves its own word: aim again */
                if (r->arg == MO_SEE && StwDead()) {  // v3.89: this world has no game code to open: the row turned itself off at its first opening word, grey with its reason
                    CK(cam && MfRowWhy(r) && !strcmp(MfRowWhy(r), MrShort(OLW_OFF_SESSION)) && Shown(i) != (float)STW_OFF, "%s: off for the session, its reason '%s'", r->label, MfRowWhy(r) ? MfRowWhy(r) : "none");
                    continue;
                }
                CK(seen == (n >= 32 ? 0xFFFFFFFFu : (1u << n) - 1u), "%s: of %d words only %08X can be entered (camera %d)", r->label, n, seen, cam);
                if (r->arg == MO_NC) CK(n == (cam ? 3 : 2), "No Clip offers %d words, the shoulder camera %d", n, cam);
            }
        }
    }
    // Fly of the ini without the camera: shown, and left by a click on the word or the arrow; it is not offered again
    for (k = 0; k < 2; ++k) {
        Page(MFP_CAMERA); i = Row("Shoulder Camera"); See(i); if (Shown(i) != 1) RowAt(i, 0.95f, &x, &y, &back), Press(x, y, i, 1, "the camera on"); Wait(700);
        Page(MFP_HENRY); i = Row("No Clip"); See(i); RowAt(i, 0.5f, &x, &y, &back); for (n = 0; n < 3 && Shown(i) != 2; ++n) Press(x, y, i, Next(i, 1), "to Fly"); Wait(700); CK(Shown(i) == 2, "Fly: %g", Shown(i));
        Page(MFP_CAMERA); i = Row("Shoulder Camera"); See(i); RowAt(i, 0.95f, &x, &y, &back); Press(x, y, i, 0, "the camera off"); Wait(700);
        Page(MFP_HENRY); i = Row("No Clip"); See(i); RowAt(i, k ? 0.02f : 0.5f, &x, &y, &back); CK(Shown(i) == 2, "Fly without the camera is shown: %g", Shown(i));
        Press(x, y, i, k ? 1.0f : 0.0f, "away from Fly"); Wait(700); RowAt(i, 0.5f, &x, &y, &back); for (n = 0; n < 4; ++n) { Press(x, y, i, (float)(((int)g_want[i] + 1) % 2), "Off and On only"); Wait(700); }
    }
    Page(MFP_CAMERA); i = Row("Shoulder Camera"); See(i); RowAt(i, 0.95f, &x, &y, &back); Press(x, y, i, 1, "the camera on"); Wait(700);
    printf("  %d rows with words: each word can be entered\n", rows);
}
static void Question(void)  // Difficulty: the word, "Confirm again", a click anywhere on it
{
    int i, k; float x, y, back; static const float kAt[4] = { 0.12f, 0.4f, 0.75f, 0.98f };
    Page(MFP_SETTINGS); i = Row("Difficulty"); See(i);
    CK(!MfRowWhy(g_mhPage.rows[i]), "Difficulty: %s", MfRowWhy(g_mhPage.rows[i]) ? MfRowWhy(g_mhPage.rows[i]) : "");
    for (k = 0; k < 4; ++k) {
        const float v = Shown(i), to = Next(i, 1); int asked;
        RowAt(i, 0.95f, &x, &y, &back); Press(x, y, i, v, "Difficulty asks first"); asked = U->ask == i && U->askTo == to; CK(asked, "Difficulty does not ask: %d, %g", U->ask, U->askTo);
        Wait(500); RowAt(i, kAt[k], &x, &y, &back); At(x, y); Frame(MFB(MFI_ML), MFB(MFI_ML), 0);
        CK(U->ask < 0 && Shown(i) == to, "a click on the question (%.2f): ask %d about %g, shown %g for %g", kAt[k], U->ask, U->askTo, Shown(i), to);
        Frame(0, 0, 0); Learn(); Wait(500);
    }
}

// ================================================================ 2. the long random run
static int Turnable(int i)  // a row the run may change: not the question's (Difficulty), not what this empty game cannot answer (health, magazines, Fly)
{
    const MfRow *r = g_mhPage.rows[i];
    if (!IsValueRow(r) || (r->flags & MFR_ASK) || !Seen(i)) return 0;
    if (r->get == McGet) return r->arg != MC_HEALTH && r->arg != MC_HER_HEALTH && r->arg != MC_HER_CURSE && r->arg != MC_HER_WEAPON && r->arg != MC_MAG_PISTOL && r->arg != MC_MAG_REVOLVER;
    return !(r->arg == MO_WORLD || r->arg == MO_HERWEAPON || r->arg == MO_BELT);
}
static void Run(float fps, int steps, unsigned seed)
{
    static const char *const kDo[10] = { "clicks", "wheel over rows", "wheel over a dial", "drags", "keys", "held keys", "the scroll bar", "pages", "the wheel button", "closed and opened" };
    int s, i, k, n, did[10] = { 0 }; const int was = g_undone + g_other, w0 = g_iniWrites; const double t0 = g_clkD; float x, y, back;
    g_fps = fps, g_rnd = seed; Page(MFP_CAMERA);
    for (s = 0; s < steps; ++s) {
        const int what = Rnd(100), dir = Rnd(2) ? 1 : -1;
        for (k = 0; k < 40; ++k) { i = Rnd(g_mhPage.n); if (Turnable(i)) break; }
        if (k == 40) { Page((U->page + 1) % MFP_N); continue; }
        if (what < 34 && i >= g_mhPage.nDial && !MfIsValue(g_mhKind[i])) {  // a click somewhere on the row
            const MfRow *const r = g_mhPage.rows[i]; const float part = Rnd(5) ? (float)Rnd(1000) / 1000.0f : -1.0f; int left;
            RowAt(i, part, &x, &y, &back), left = r->kind == MF_CHOICE && part >= 0 && x < back;
            Press(x, y, i, r->kind == MF_SWITCH ? Other(i) : Next(i, left ? -1 : 1), left ? "a click on the left arrow" : "a click"), ++did[0];
        } else if (what < 44) {
            RowAt(g_mhPage.nDial + U->scroll + Rnd(G.vis), (float)Rnd(1000) / 1000.0f, &x, &y, &back); At(x, y); Frame(0, 0, 0);
            for (k = 1 + Rnd(8); k > 0; --k) { Frame(0, 0, dir); Did(-1, 0, "the wheel over the rows"); Hold(0, Rnd(200)); } ++did[1];
        } else if (what < 52 && i < g_mhPage.nDial) {
            float cx, cy, r; MfDialAt(&G, i, g_mhPage.nDial, &cx, &cy, &r); At(cx + (float)(Rnd(20) - 10), cy + (float)(Rnd(20) - 10)); Frame(0, 0, 0);
            for (k = 1 + Rnd(6); k > 0; --k) { const float to = Next(i, dir); Frame(0, 0, dir); Did(i, to, "the wheel over a dial"); Hold(0, Rnd(200)); } ++did[2];
        } else if (what < 66 && MfIsValue(g_mhKind[i])) {  // a drag, held still for a while, let go
            const MfRow *const r = g_mhPage.rows[i]; const int grey = MfRowWhy(r) != NULL; float u = (float)Rnd(1001) / 1000.0f, cx = 0, cy = 0, rad = 0; MfBox b;
            if (i < g_mhPage.nDial) MfDialAt(&G, i, g_mhPage.nDial, &cx, &cy, &rad); else MfTrackBox(&G, i - g_mhPage.nDial - U->scroll, &b);
            n = 2 + Rnd(12);
            for (k = 0; k < n; ++k) {
                float to;
                if (rad > 0) { const float a = HST_DIAL_A0 + HST_DIAL_SPAN * u; At(cx + 0.95f * rad * sinf(a), cy - 0.95f * rad * cosf(a)); to = r->lo + u * (r->hi - r->lo); }
                else { At(b.x + u * b.w, b.y + 0.5f * b.h); to = r->lo + (g_mx - b.x) / b.w * (r->hi - r->lo); }
                if (!k) Frame(0, 0, 0);
                Frame(MFB(MFI_ML), k ? 0 : MFB(MFI_ML), 0);
                if (!grey && fabsf(Shown(i) - to) < 0.51f * MfRowStep(r)) g_want[i] = Shown(i);  // (half way between two steps either is right)
                Did(i, g_want[i], "a drag"); if (!grey) CK(fabsf(Shown(i) - Snap(r, to)) <= 1.01f * MfRowStep(r), "%s: dragged to %g, shows %g", r->label, Snap(r, to), Shown(i));
                Hold(MFB(MFI_ML), Rnd(4) ? Rnd(60) : Rnd(1500));
                u += (float)(Rnd(401) - 200) / 1000.0f, u = u < 0 ? 0 : u > 1 ? 1 : u;
            }
            Frame(0, 0, 0); Same(-1, "a drag let go"); ++did[3];
        } else if (what < 82) {  // a key on the chosen row
            const int kKey[6] = { MFI_KL, MFI_KR, MFI_KU, MFI_KD, MFI_ENTER, MFI_DEL }, c = kKey[Rnd(6)], f = U->focus;
            if (c == MFI_KU || c == MFI_KD) Key(c, -1, 0, "up / down");
            else if (f >= 0 && Turnable(f)) { const MfRow *r = g_mhPage.rows[f]; Key(c, f, c == MFI_KL ? Next(f, -1) : c == MFI_KR ? Next(f, 1) : c == MFI_ENTER ? Other(f) : MfRowWhy(r) || r->def < MfRowLo(r) ? g_want[f] : r->def, "a key"); }
            ++did[4];
        } else if (what < 88 && Turnable(U->focus)) {  // left / right held: it only runs that way
            const int f = U->focus; float v; const double t = g_clkD + Rnd(2500); Frame(MFB(dir > 0 ? MFI_KR : MFI_KL), MFB(dir > 0 ? MFI_KR : MFI_KL), 0); Did(f, Next(f, dir), "a key"); v = g_want[f];
            while (g_clkD < t) { Frame(MFB(dir > 0 ? MFI_KR : MFI_KL), 0, 0); CK((Shown(f) - v) * (float)dir >= 0, "%s ran back while the key was held: %g to %g", Name(f), v, Shown(f)); v = g_want[f] = Shown(f); Did(f, v, "a held key"); }
            Frame(0, 0, 0); Same(-1, "a held key let go"); ++did[5];
        } else if (what < 92 && g_mhPage.n - g_mhPage.nDial > G.vis) {
            At(G.bar.x + 1, G.bar.y + G.bar.h * (float)Rnd(100) / 100.0f); Frame(0, 0, 0); Frame(MFB(MFI_ML), MFB(MFI_ML), 0); Did(-1, 0, "the scroll bar");
            for (k = Rnd(8); k > 0; --k) { At(G.bar.x, G.bar.y + G.bar.h * (float)Rnd(100) / 100.0f); Frame(MFB(MFI_ML), 0, 0); Did(-1, 0, "the scroll bar"); }
            Frame(0, 0, 0); CK(U->focus < 0 || Seen(U->focus), "%s is chosen and out of sight", Name(U->focus)); Same(-1, "the scroll bar let go"); ++did[6];
        } else if (what < 96) { k = Rnd(MFP_N); if (!Rnd(4)) Reopen("the run"), ++did[9]; else if (k != U->page) Page(k); ++did[7]; }
        else { Frame(MFB(MFI_MM), MFB(MFI_MM), 0); Did(-1, 0, "the wheel pressed"); Hold(MFB(MFI_MM), Rnd(500)); Frame(0, 0, 0); Did(-1, 0, "the wheel let go"); ++did[8]; }
        CK(g_mhSt.st == MFS_OPEN, "the menu closed");
        CK(U->focus < 0 || Seen(U->focus), "%s is chosen and out of sight", Name(U->focus));
        k = Rnd(10); Wait(k < 5 ? Rnd(300) : k < 9 ? 300 + Rnd(1200) : 0);
        if (!U->edit.dirty && !Rnd(8)) for (k = 0; k < g_mhPage.n; ++k) if (Turnable(k)) InFile(k);
    }
    Wait(1700); for (k = 0; k < g_mhPage.n; ++k) if (Turnable(k)) InFile(k);
    printf("  %3.0f fps: %d steps in %.0f s of the game, %d writes, %d undone or wrong (", fps, steps, (g_clkD - t0) / 1000, g_iniWrites - w0, g_undone + g_other - was);
    for (k = 0; k < 10; ++k) printf("%s%s %d", k ? ", " : "", kDo[k], did[k]); printf(")\n");
}
// v3.89 FB: an ini of v3.88 (dof.inc FogReadIni on the stand-in file): the fog's rows once, no old key touched, and not a second time
static void OldIni(void)
{
    char b[32];
    int fog, den, cx;
    for (cx = 0; cx < 2; ++cx) for (fog = 0; fog < FOG_N; ++fog) for (den = 0; den < FOGD_N; ++den) {
        const FogRowsNewT n = FogRowsFrom(fog, den, cx);
        TestWpps("ScreenEffects", "FogType", NULL, ""), TestWpps("ScreenEffects", "FogWeight", NULL, ""), TestWpps("ScreenEffects", "FogCeiling", NULL, "");
        TestWpps("ScreenEffects", "Fog", kFogName[fog], ""), TestWpps("ScreenEffects", "FogDensity", kFogDenName[den], ""), TestWpps("ScreenEffects", "FogColour", "Blue", "");
        FxrSet(FXR_STYLE, cx, 0), FogReadIni();
        CK(g_fogRow[0] == n.type && g_fogRow[1] == n.level && g_fogCeil == n.ceil && g_fogCol == FogParseWord("Blue", kFogColName, FOGC_N) && g_fogRow[2] == FTT_TYPE,
           "Fog %s Density %s: %ld %ld %ld", kFogName[fog], kFogDenName[den], g_fogRow[0], g_fogRow[1], g_fogCeil);
        TestWpps("ScreenEffects", "FogType", NULL, ""), TestWpps("ScreenEffects", "FogWeight", NULL, ""), TestWpps("ScreenEffects", "FogCeiling", NULL, "");
        for (int again = 0; again < 2; ++again) {  // the same from a write-protected ini, at each start
            g_testRo = 1, FogReadIni(), g_testRo = 0;
            CK(g_fogRow[0] == n.type && g_fogRow[1] == n.level && g_fogCeil == n.ceil, "write-protected, Fog %s Density %s: %ld %ld %ld", kFogName[fog], kFogDenName[den], g_fogRow[0], g_fogRow[1], g_fogCeil);
            TestGpps("ScreenEffects", "FogType", "-", b, sizeof b, ""); CK(!strcmp(b, "-"), "and nothing was written: %s", b);
        }
        FogReadIni();
        TestGpps("ScreenEffects", "Fog", "", b, sizeof b, ""); CK(!strcmp(b, kFogName[fog]), "the old Fog stays: %s", b);
        TestGpps("ScreenEffects", "FogDensity", "", b, sizeof b, ""); CK(!strcmp(b, kFogDenName[den]), "the old FogDensity stays: %s", b);
        TestWpps("ScreenEffects", "Fog", "Ultra", ""), FogReadIni(); CK(g_fogRow[0] == n.type && g_fogRow[1] == n.level, "once only");
        if (n.ceil) { FogSetRow(1, n.level ? 0 : 1, 1), TestGpps("ScreenEffects", "FogCeiling", "-", b, sizeof b, ""); CK(!strcmp(b, "-") && !g_fogCeil, "a new Density takes the ceiling away: %s", b); }
    }
    FxrSet(FXR_STYLE, 0, 0), TestWpps("ScreenEffects", "Fog", NULL, ""), TestWpps("ScreenEffects", "FogDensity", NULL, ""), TestWpps("ScreenEffects", "FogColour", "World", "");
    TestWpps("ScreenEffects", "FogType", "Off", ""), TestWpps("ScreenEffects", "FogWeight", "Medium", ""), TestWpps("ScreenEffects", "FogCeiling", NULL, ""), FogReadIni();
    CK(g_fogRow[0] == FTY_OFF && g_fogRow[1] == FOGW_MEDIUM && !g_fogCeil, "a new install: Fog Off");
}
// v3.91 TABS: what is PAINTED is what is hit: each of the 13 pictures of the rail is drawn once, inside the window, on its own tab
static void Tabs(void)
{
    static const int kR[8][2] = { {640,480},{800,600},{1024,768},{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160} };
    static const int kIcon[13] = { HSI_HEART, HSI_BLADES, HSI_ITEMS, HSI_ENEMY, HSI_DIE, HSI_CAMERA, HSI_PICTURE, HSI_WAVES, HSI_EYE, HSI_SPEAKER, HSI_TRAVEL, HSI_FRIEND, HSI_SETTINGS };
    static HstVtx mem[MF_VTX];
    static HstBatch b;
    HstLook look; HstPick pick; MfView v; MfGeo g;
    int i, s, t, q, bad = 0;
    memset(&pick, 0, sizeof pick), pick.style = HSS_FLAT, pick.opacity = 1.0f, pick.bright = 0.7f;
    HstLookMake(&look, &pick, HBT_STOCK, 1.0f), look.cells = 1;
    memset(&v, 0, sizeof v);
    v.g = &g, v.p = &g_mhPage, v.ui = &g_mhUi, v.an = &g_mhAn;
    for (i = 0; i < MFK_N; ++i) v.cap[i] = "A";
    for (i = 0; i < 8; ++i) for (s = 100; s <= 150; s += 25) {
        MfLayoutPage(kR[i][0], kR[i][1], s, 1.0f, 0.5f, g_mhPage.nDial, 0, &g);
        HstBegin(&b, mem, MF_VTX, (float)kR[i][0], (float)kR[i][1]);
        MfPaint(&b, &look, HstFontNow(), &v);
        for (t = 0; t < 13; ++t) {
            const float u0 = (512.0f + 64.0f * (float)(kIcon[t] & 7)) / HST_AW, v0 = (512.0f + 64.0f * (float)(kIcon[t] >> 3)) / HST_AW;
            int found = 0, x = -1;
            for (q = 0; q + 3 <= b.n; q += 3) {
                float ax = 1e9f, ay = 1e9f, cx = -1e9f, cy = -1e9f, au = 9, av = 9;
                int k;
                for (k = 0; k < 3; ++k) {
                    const HstVtx *p = &b.v[q + k];
                    if (p->x < ax) ax = p->x; if (p->x > cx) cx = p->x; if (p->y < ay) ay = p->y; if (p->y > cy) cy = p->y;
                    if (p->u < au) au = p->u; if (p->v < av) av = p->v;
                }
                if (fabsf(au - u0) > 0.001f || fabsf(av - v0) > 0.001f) continue;
                if (fabsf(0.5f * (ax + cx) - (g.rail.x + 30.0f * g.u)) > 2.0f) continue;
                if (MfHit(&g, 0, 0, 0, g_mhKind, 0.5f * (ax + cx), 0.5f * (ay + cy), &x) != MFH_RAIL || x != t || cy > g.win.y + g.win.h) ++bad;
                ++found;
            }
            if (found != 2) ++bad;  // one quad, two triangles
        }
    }
    CK(!bad, "the rail: %d pictures not where their tab is hit", bad);
}
int main(int argc, char **argv)
{
    int k;
    if (argc < 2 || strcmp(argv[1], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32]; STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; DWORD rc = 1; void *m;
            GetModuleFileNameA(NULL, exe, sizeof exe); sprintf_s(cmd, sizeof cmd, "\"%s\" child %s", exe, argc > 1 ? argv[1] : "");
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            m = VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
            if (!m) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread); if (WaitForSingleObject(pi.hProcess, 300000)) TerminateProcess(pi.hProcess, 8), printf("no end after 300 s\n");
            GetExitCodeProcess(pi.hProcess, &rc); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    memset((void *)0x401000, 0xC3, 0x1BE000);
    *(int *)0x1236D4C = 6; *(int *)0xFD5A84 = 2; *(int *)0xFD5A90 = 4; *(int *)0x5D524C = W; *(int *)0x5D5250 = H; *(float *)0x10A0F28 = 100.0f; *(float *)0x10A0F4C = 100.0f;
    { static const BYTE lv[24] = { 112, 116, 120, 124, 128, 132, 136, 140, 144, 0, 0, 0, 128, 80, 96, 112, 128, 144, 160, 176, 192 }; memcpy((void *)0x5C5AA8, lv, 24); }
    CFG[0x10] = 4; CFG[0x15] = 4; CFG[0x0B] = 1; CFG[0x14] = 1; CFG[0x19] = 1;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini"); InitializeCriticalSection(&g_gpLock); g_hwnd = (HWND)(ULONG_PTR)1;
    for (k = 0; k < NKEYS; ++k) if (kIniKeys[k].def && kIniKeys[k].def[0]) TestWpps(kIniKeys[k].section, kIniKeys[k].key, kIniKeys[k].def, "");  // a new install's file
    TestWpps("Camera", "Enable", "1", "");  // the shoulder camera on: its rows are not grey
    g_camOwner = CAM_OWN_REFINED; g_camHooked = 1; g_enmFollowReady = 1; g_fpsHigh = 1; g_fpsSel = 1; g_fxOn = 1; g_subOn = 1; g_moveOn = g_medOn = g_ohkOn = 1; g_rateHooks = 1; g_ncReady = g_dpReady = g_aiReady = g_echoReady = 1;
    g_drkIn = 3;  // v3.91 DROW: every hook in: the darkness' call stands (no game code here for its byte check)
    CamReadIni(1), HudSetInit();
    MfUiInit(U, 1, 0.5f); MfRowsInit(); g_mhOn = 1; g_mhLive = 0; MfStTaken(&g_mhSt, 1, TestTick()); MhBegin(TestTick()); MhGeo(&G);
    g_fpsUser = kFps[g_fpsSel], g_force = InForce();
    OldIni();
    TestWpps("Test", "Start", "1", ""); for (k = 0; k < 90; ++k) Frame(0, 0, 0);  // both polls have read this file
    g_force = InForce(); Learn();
    Tabs();
    printf("the user's points\n"); Cycle(MFP_ENEMIES, "Pursuit"); Cycle(MFP_HUD, "Health Bars"); Cycle(MFP_CAMERA, "Side"); Cycle(MFP_CAMERA, "Tilt Speed");
    Hand(); Rate(); Mouse(); List(); Custom(); OnClose(); Cycles(); Question();
    printf("the random run\n"); k = argc > 2 ? atoi(argv[2]) : 1500;
    Run(30, k, 1), Run(60, k, 2), Run(120, k, 3), Run(180, k, 4);
    CK(g_mhPage.n > 0 && !g_acted, "the run"); printf("  rows that followed another row: %d (Filter Strength)\n", g_depN);
    printf("menuflow_test: %d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
