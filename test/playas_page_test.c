// playas_page_test.c: v3.92 PASB, v3.102.0 PLAYAS: the part "Play As" of the page Enemies of the floating menu: the real menu frame (menu.inc MhFrameC), the real rows, the real core (playas.inc) and a
// stand-in block with 17 kinds, all over the exe's own image. The core's test is compiled in: its room, its frame, its two stand-in Playable Eileens.
//   usage: as playas_host_test.exe; a third argument "pic:<out.bin>" writes the page's pictures for tools\hudstyle_render.py.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <string.h>
static int g_iniOther;
static BOOL WINAPI TWpps(const char *s, const char *k, const char *v, const char *p)
{
    (void)p;
    (void)s, (void)k, (void)v, ++g_iniOther;
    return TRUE;
}
static DWORD WINAPI TGpps(const char *s, const char *k, const char *d, char *o, DWORD n, const char *p)
{
    (void)s, (void)k, (void)p;
    strncpy_s(o, n, d ? d : "", _TRUNCATE);
    return (DWORD)strlen(o);
}
static HWND WINAPI TFg(void) { return (HWND)(ULONG_PTR)1; }
#define WritePrivateProfileStringA TWpps
#define GetPrivateProfileStringA TGpps
#define GetForegroundWindow TFg
#define main CoreMain
#include "playas_host_test.c"
#undef main
#define U (&g_mhUi)
#define P (&g_mhPage)
#define B0 (g_mrCount[MFP_ENEMIES])  // the page's own rows; ours come behind them

static const int kR[8][2] = { {640,480},{800,600},{1024,768},{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160} };
static MfGeo G_;
static int g_heals, g_hudOn = -1, g_sounds;
static int __cdecl StubHeal(int slot, float a) { (void)slot; ++g_heals; GF(0x10A0F28) += a; return 0; }
static void __cdecl StubHud(void) { g_hudOn = *(BYTE *)0x1079C30; }
static int __cdecl StubSound(int id) { (void)id; return ++g_sounds; }

static void Size(int w, int h, int size) { G(0x5D524C) = w, G(0x5D5250) = h, g_mhSize = size; MhGeo(&G_); }
static void Step(unsigned live, unsigned press)  // one tick of the open menu: the world stands, the core's tick runs
{
    g_now += 33;
    PaTick();
    if (g_mhSt.st == MFS_LEAVING) { g_mhSt.st = MFS_CLOSED; return; }
    if (g_mhSt.st != MFS_OPEN) return;
    g_mhIn.live = live, g_mhIn.press |= press, g_mhIn.mouse = 1;
    MhFrameC();
    MhGeo(&G_);
}
static void Wait(int ms) { for (; ms > 0; ms -= 33) Step(0, 0); }
static void Open(int page)
{
    g_mhSt.st = MFS_CLOSED;
    MfStTaken(&g_mhSt, 1, g_now), g_mhSt.started = 1;
    if (page >= 0 && U->page != page) MfUiPage(U, page, g_now);
    MhBegin(g_now), MhGeo(&G_), Step(0, 0);
}
static void Close(void) { if (g_mhSt.st == MFS_OPEN) Step(MFB(MFI_ESC), MFB(MFI_ESC)), Step(0, 0); CK(g_mhSt.st == MFS_CLOSED, "closed"); }
static int RowIs(const char *l) { int i; for (i = B0; i < P->n; ++i) if (!strncmp(P->rows[i]->label, l, strlen(l))) return i; return -1; }
static int RowAct(int act, int from) { int i; for (i = from; i < P->n; ++i) if (P->rows[i]->arg >> 16 == act && P->kind[i] != MF_HEAD) return i; return -1; }
static int RowKind(const char *l) { int i; for (i = 0; i < P->n; ++i) if (P->rows[i]->arg >> 16 == PPA_KIND && P->kind[i] != MF_HEAD && !strcmp(P->rows[i]->label, l)) return i; return -1; }  // v3.92 MAKE: its line under "All beings"
static void Key(int b) { Step(MFB(b), MFB(b)); Step(0, 0); }
static void Aim(int row) { U->focus = row, MfUiShow(U, P, &G_); }
static void Click(int row, float part)  // on the row, where it is painted
{
    MfBox b;
    Aim(row), MfRowBox(&G_, row - P->nDial - U->scroll, &b);
    g_mhIn.mx = b.x + part * b.w, g_mhIn.my = b.y + 0.5f * b.h;
    Step(MFB(MFI_ML), MFB(MFI_ML)); Step(0, 0);
}
static void ClickTab(int place) { g_mhIn.mx = G_.rail.x + 20 * G_.u, g_mhIn.my = G_.rail.y + (12 + MfTabPitch(&G_) * ((float)place + 0.5f)) * G_.u; Step(MFB(MFI_ML), MFB(MFI_ML)); Step(0, 0); }

// ---- the painting: nothing lost, nothing outside the window, every icon of the rail on its own tab
static HstVtx g_mem[MF_VTX];
static HstBatch g_b;
static void Paint(int w, int h, int size)
{
    static const unsigned char kIcon[13] = { HSI_HEART, HSI_BLADES, HSI_ITEMS, HSI_ENEMY, HSI_DIE, HSI_CAMERA, HSI_PICTURE, HSI_WAVES, HSI_EYE, HSI_SPEAKER, HSI_TRAVEL, HSI_FRIEND, HSI_SETTINGS };
    HstPick pick; HstLook look; MfView v; MfGeo g; int i, q, t, bad = 0;
    float last = 0, far_ = -99.0f;
    memset(&pick, 0, sizeof pick), pick.style = HSS_FLAT, pick.opacity = 1.0f, pick.bright = 0.7f;
    HstLookMake(&look, &pick, HBT_STOCK, 1.0f), look.cells = 1;
    memset(&v, 0, sizeof v), v.p = P, v.ui = U, v.an = &g_mhAn, v.g = &g, v.word = MhWord;
    for (i = 0; i < MFK_N; ++i) v.cap[i] = "A";
    MfLayoutPage(w, h, size, 1.0f, 0.5f, P->nDial, 0, &g);
    HstBegin(&g_b, g_mem, MF_VTX, (float)w, (float)h);
    MfPaint(&g_b, &look, HstFontNow(), &v);
    for (i = 0; i < g_b.n; ++i) {
        const float dx = max(g.win.x - g_b.v[i].x, g_b.v[i].x - g.win.x - g.win.w) / g.u, dy = max(g.win.y - g_b.v[i].y, g_b.v[i].y - g.win.y - g.win.h) / g.u;
        far_ = max(far_, max(dx, dy));
    }
    CK(!g_b.lost && far_ < 34.0f, "%dx%d %d: page %d: %d lost, drawn %.1f units outside the window", w, h, size, U->page, g_b.lost, far_);
    for (t = 0; t < MF_PAGES; ++t) {
        const int page = t, ic = kIcon[page];
        const float u0 = (512.0f + 64.0f * (float)(ic & 7)) / HST_AW, v0 = (512.0f + 64.0f * (float)(ic >> 3)) / HST_AW;
        int found = 0, x = -1;
        for (q = 0; q + 3 <= g_b.n; q += 3) {
            const HstVtx *p = &g_b.v[q];
            const float au = min(p[0].u, min(p[1].u, p[2].u)), av = min(p[0].v, min(p[1].v, p[2].v)), cy = 0.5f * (min(p[0].y, min(p[1].y, p[2].y)) + max(p[0].y, max(p[1].y, p[2].y)));
            if (fabsf(au - u0) > 0.001f || fabsf(av - v0) > 0.001f || p[0].x > g.win.x + 58 * g.u) continue;
            if (MfHit(&g, 0, 0, 0, g_mhKind, g.rail.x + 30 * g.u, cy, &x) != MFH_RAIL || x != page || cy + 12 * g.u > g.win.y + g.win.h) ++bad;
            if (!found && t && cy - last < 24.0f * g.u) ++bad;  // (two pictures of 24 units never touch)
            last = cy, ++found;
        }
        if (found != 2) ++bad;
    }
    CK(!bad, "%dx%d %d: %d pictures of the rail wrong", w, h, size, bad);
}
// ---- every row in this state: the texts, the picture at 8 x 3 sizes, a click on each grey row, a step of the focus by keys and pad
static int g_states;
static void State(const char *what)
{
    int i, r, s, n = P->n;
    ++g_states;
    CK(U->page == MFP_ENEMIES && n > B0 + 1 && P->kind[B0] == MF_HEAD && !strncmp(P->rows[B0]->label, "Play As: ", 9), "%s: the page (%d rows)", what, n);
    for (i = B0; i < n; ++i) {
        const MfRow *w = P->rows[i];
        const char *why = MfRowWhy(w);
        const int act = w->arg >> 16, list = act == PPA_HERE || act == PPA_KIND || act == PPA_STRIKE || act == PPA_MOVE || P->kind[i] == MF_HEAD;
        CK(strlen(w->label) >= 1 && strlen(w->label) <= (list ? 43u : 18u), "%s: the label '%s'", what, w->label);
        CK(strlen(w->help) <= 60 && (P->kind[i] == MF_HEAD || why || w->help[0]), "%s: the help of '%s': '%s'", what, w->label, w->help);
        CK(!why || (Texts(why) && strlen(why) > 5 && why[strlen(why) - 1] == '.'), "%s: '%s' refuses with '%s'", what, w->label, why ? why : "");
    }
    for (r = 0; r < 8; ++r) for (s = 100; s <= 150; s += 25) Paint(kR[r][0], kR[r][1], s);
    for (i = B0; i < n && i < P->n; ++i) {  // a grey row: nothing happens, by the mouse, a key, the pad
        const int st = g_paSt, wish = g_paWishOn;
        if (P->kind[i] == MF_HEAD || !MfRowWhy(P->rows[i])) continue;
        Click(i, 0.4f), Aim(i), Key(MFI_ENTER), Aim(i), Key(MFI_A);
        CK(g_mhSt.st == MFS_OPEN && !g_mhCloseSoon && g_paSt == st && g_paWishOn == wish, "%s: the grey row %d did something", what, i);
    }
    for (Aim(MfFocusMove(P, -1, 1, 0)), i = r = 0; i < n + 2; ++i) { const int f = U->focus; Key(i & 1 ? MFI_KD : MFI_PD); r += f != U->focus; CK(MfCanFocus(P, U->focus), "%s: the focus is on a row", what); }
    CK(r > 0, "%s: the keys move", what);
}
static void Session(void)  // another start of the game: only the ini is left
{
    if (g_paOn) Fresh();
    g_papN = 0, g_papCam[0] = g_papCam[1] = 1.0f;
    MfUiInit(U, 1, 0.5f), g_mhSt.st = MFS_CLOSED;
    PaSet(PAV_STRENGTH, 3), PaSet(PAV_HUNT, 1), PaSet(PAV_HURT_HER, 0);
}
static void Load(const char *f)
{
    char p[MAX_PATH];
    sprintf(p, "%s\\%s", g_dir, f);
    CK(PaLoad(p, g_exeFile) == PAF_OK, "%s", f), g_paOn = 1;
    if (g_paFile.kindN) Fresh();
}

static void TestPart(void)  // no file: the page Enemies is what it was; a file: its own rows, then ours
{
    int i, r, z;
    g_paOn = 0, Session(), Size(1920, 1080, 100), Open(MFP_ENEMIES);
    CK(P->n == B0 && MfRowCount(MFP_ENEMIES) == B0, "no file: %d rows of %d", P->n, B0);
    Close(), Load("standin17.dat"), Session(), Open(MFP_ENEMIES);
    CK(P->n == B0 + g_papN && g_papN > 20 && P->n <= MF_MAXROWS, "a file: %d rows", P->n);
    for (i = 0; i < P->n; ++i) CK(i < B0 ? P->rows[i] == &g_mrDef[g_mrFirst[MFP_ENEMIES] + i] && !PaPIdOf(P->rows[i]) : P->rows[i] == &g_papRow[i - B0] && PaPIdOf(P->rows[i]) && P->rows[i]->page == MFP_ENEMIES, "row %d", i);
    CK(P->nDial == 1 && P->kind[0] == MF_DIAL, "its dial stands on top");
    CK(PPG_ROWS + B0 <= MF_MAXROWS, "the longest list fits: %d + %d", PPG_ROWS, B0);
    for (i = 0; i < 13; ++i) { ClickTab(i); CK(U->page == i, "place %d is page %d", i, U->page); for (r = 0; r < 8; ++r) for (z = 100; z <= 150; z += 25) Paint(kR[r][0], kR[r][1], z); }
    CK(PaPIdOf(P->rows[0]) == 0 && PaPIdOf(NULL) == 0, "a row of another page is not ours");
    Close();
}

static int HereRow(int foe) { int i; for (i = 0; i < P->n; ++i) if (P->rows[i]->arg >> 16 == PPA_HERE && g_paBody[P->rows[i]->arg & 0xFFFF].task == g_foe[foe]) return i; return -1; }
static void TestTakeByPage(void)
{
    float lift;  // v3.104.0 PLAYASFIX
    static const int kBy[3] = { MFI_ENTER, MFI_A, -1 };
    int i, k, foe, n, r;
    float to;
    Session(), InPlay(), Snap(), Size(1920, 1080, 100);
    Open(MFP_ENEMIES), State("Henry");
    CK(!strcmp(P->rows[B0]->label, "Play As: Henry") && RowAct(PPA_BACK, 0) < 0 && RowAct(PPA_HENRY, 0) < 0 && RowAct(PPA_SAVE, 0) < 0, "Henry, no Eileen here");
    for (n = i = 0; i < P->n; ++i) n += P->rows[i]->arg >> 16 == PPA_KIND;
    for (r = i = 0; i < PaKindCount(); ++i) { PaKindInfo q; int j; PaKindAt(i, &q); for (j = 0; j < q.looks; ++j) r += PaLookName(i, j) != NULL; }
    CK(PaKindCount() == 17 && n == r && n > 17, "every look of the 17 kinds has its line: %d of %d", n, r);
    i = RowIs("Stand-in 7A"), CK(i > 0 && !strcmp(P->rows[i]->help, "1 attack, flies, climbs walls, hang down."), "what it can do: '%s'", i > 0 ? P->rows[i]->help : "-");
    i = RowIs("Stand-in 1A"), CK(i > 0 && !strcmp(P->rows[i]->help, "3 attacks, walk."), "'%s'", i > 0 ? P->rows[i]->help : "-");
    i = RowIs("Stand-in 9A"), CK(i > 0 && !strncmp(P->rows[i]->help, "No attack, walk", 15), "'%s'", i > 0 ? P->rows[i]->help : "-");
    Close();
    for (foe = 0; foe < FOES; ++foe) for (k = 0; k < 3; ++k) {
        int ask;
        if (TaskSlotOk(g_foe[foe]) == 0) continue;
        g_paGhostSaid = 0, Open(MFP_ENEMIES), i = HereRow(foe), CK(i > 0, "foe %d has a line", foe);
        if (i < 0) { Close(); continue; }
        ask = (P->rows[i]->flags & MFR_ASK) != 0;
        CK(ask == ((PaAsk(PAA_TAKE_HERE, P->rows[i]->arg & 0xFFFF)) != NULL) && !MfRowWhy(P->rows[i]), "asks: %d", ask);
        if (kBy[k] < 0) Click(i, 0.4f); else Aim(i), Key(kBy[k]);
        if (ask) {
            CK(U->ask == i && g_mhSt.st == MFS_OPEN && !g_paWishOn, "the question first");
            Wait(400), CK(U->ask == i, "it stays");
            if (kBy[k] < 0) Click(i, 0.4f); else Key(kBy[k]);
        }
        CK(g_mhSt.st == MFS_CLOSED && g_paWishOn && g_paSt == PAS_OFF, "accepted: the menu closes (state %d, wish %d)", g_mhSt.st, g_paWishOn);
        Frames(2), CK(g_paSt == PAS_PLAY && g_paNow.task == g_foe[foe], "and you are that one (%s)", g_mhSay);
        Open(MFP_ENEMIES);
        if (!k) State("a being");
        CK(strstr(P->rows[B0]->label, PaYou()) && strstr(P->rows[B0]->label, "100 %") && RowAct(PPA_HERE, 0) < 0 && RowAct(PPA_KIND, 0) < 0 && RowIs("Back to Eileen") < 0, "you are: %s", P->rows[B0]->label);
        i = RowAct(PPA_SAVE, 0), CK(i > 0 && MfRowWhy(P->rows[i]) == kPaSave, "no saving: said here too");
        i = RowIs("Strength"), Aim(i), Key(MFI_KR), CK(PaGet(PAV_STRENGTH) == 4.0f, "Strength %g", PaGet(PAV_STRENGTH));
        Aim(i), Key(MFI_DEL), CK(PaGet(PAV_STRENGTH) == 3.0f, "Reset");
        i = RowIs("Enemies Hunt You"), Click(i, 0.4f), CK(PaGet(PAV_HUNT) == 0.0f, "Enemies Hunt You off"), Click(i, 0.4f), CK(PaGet(PAV_HUNT) == 1.0f, "on");
        i = RowIs("Can Hurt Eileen"), Aim(i), Key(MFI_A), CK(PaGet(PAV_HURT_HER) == 1.0f, "Can Hurt Eileen on"), Aim(i), Key(MFI_Y), CK(PaGet(PAV_HURT_HER) == 0.0f, "off again");
        i = RowIs("What You Can Do"), Click(i, 0.4f), CK(g_mhSt.st == MFS_OPEN && !strcmp(g_mhSay, P->rows[i]->help), "what you can do: %s", g_mhSay);
        i = RowIs("Back to Henry");
        if (kBy[k] < 0) Click(i, 0.4f); else Aim(i), Key(kBy[k]);
        Off("back by the page"), Session();
    }
    // the camera: the same settings without a being, eased to its factors, exactly back; the same time at every rate
    for (k = 30; k <= 180; k += k == 30 ? 30 : k == 60 ? 60 : 60) {
        const CamCfg *c; float d, h, half = 0; int ms;
        const CamCfg was = (g_cam.dist = 800.0f, g_cam.height = 330.0f, g_cam);
        CK(PaPCam(&g_cam, &lift) == &g_cam, "Henry: the very same settings");
        CK(Take(3), "a being with 0.84 / 0.04"), PaPCam(&g_cam, &lift);
        for (ms = 0; ms < 3000; ms += 1000 / k) { g_now += 1000 / k; c = PaPCam(&g_cam, &lift); if (ms < 300) half = c->dist; }
        d = c->dist, h = c->height;
        CK(fabsf(d - 672.0f) < 0.01f && fabsf(h - 13.2f) < 0.01f && half > 673.0f && half < 760.0f && c->side == g_cam.side, "%d fps: %g / %g, after 0.3 s %g", k, d, h, half);
        CK(!memcmp(&was, &g_cam, sizeof was), "the settings themselves are never changed");
        PaAct(PAA_BACK, 0), Frames(3), to = PaPCam(&g_cam, &lift)->dist, CK(to > 672.0f && to < 800.0f, "the way back is eased: %g", to);
        Off("the camera's being");
        for (ms = 0; ms < 3000; ms += 1000 / k) g_now += 1000 / k, c = PaPCam(&g_cam, &lift);
        CK(c == &g_cam && !memcmp(&was, &g_cam, sizeof was), "exactly back"), Fresh();
    }
}

static void TestFollow(void)  // a question and the chosen row stay with their being
{
    int i, a, b;
    Session(), InPlay(), Snap(), Open(MFP_ENEMIES);
    a = HereRow(0), b = HereRow(1), CK(a > 0 && b == a + 1 && (P->rows[b]->flags & MFR_ASK), "two neighbours, the second asks");
    Aim(b), Key(MFI_ENTER), CK(U->ask == b, "asked"), Wait(400);
    g_hp[0][0] = 0.0f, Wait(1200);  // the first one dies
    CK(HereRow(0) < 0 && HereRow(1) == a && U->focus == a && U->ask == a, "the line moved up, question and choice with it (%d, %d)", U->focus, U->ask);
    Key(MFI_ENTER), Frames(2), CK(g_paSt == PAS_PLAY && g_paNow.task == g_foe[1], "the yes takes the one that was asked about");
    PaAct(PAA_BACK, 0); { int k; for (k = 0; k < 200 && g_paSt != PAS_OFF; ++k) Frame(); }
    g_paGhostSaid = 0, Fresh(), Open(MFP_ENEMIES), b = HereRow(1), Aim(b), Key(MFI_ENTER), CK(U->ask == b, "asked again"), Wait(400);
    g_hp[1][0] = 0.0f, Wait(1200), CK(HereRow(1) < 0 && U->ask < 0 && MfCanFocus(P, U->focus), "it died: the question is gone");
    i = g_paWishOn, Key(MFI_ESC), CK(!i && !g_paWishOn, "nobody was taken"), Close();
    g_hp[0][0] = g_hp[1][0] = 50.0f;
    // the menu opened again: the chosen row is its being's still, or, when its line is gone, the first one of ours
    Fresh(), InPlay(), Snap(), Open(MFP_ENEMIES), a = HereRow(1), Aim(a), Close(), g_hp[0][0] = 0.0f, Open(-1), CK(U->focus == HereRow(1) && U->focus == a - 1, "opened again: %d, was %d", U->focus, a), Close(), g_hp[0][0] = 50.0f;
    Open(MFP_ENEMIES), Aim(HereRow(0)), Key(MFI_ENTER), Frames(2), CK(g_paSt == PAS_PLAY, "taken"), Open(-1), CK(U->focus == RowIs("Back to Henry") && U->focus > B0, "its line is gone: Back to Henry (%d)", U->focus);
    Aim(2), Close(), Open(-1), CK(U->focus == 2, "a row of the page's own stays"), Close(), PaAct(PAA_BACK, 0), Off("opened again"), Fresh();
    {   // a bar that is being dragged, while a line above it comes and goes
        MfBox m; int bar;
        Open(MFP_ENEMIES), bar = RowIs("Strength"), Aim(bar), MfRowBox(&G_, bar - P->nDial - U->scroll, &m);
        for (a = 0; a < 100 && !(U->grab == MFH_TRACK && U->grabRow == bar); ++a) g_mhIn.mx = m.x + (0.5f + 0.005f * a) * m.w, g_mhIn.my = m.y + 0.5f * m.h, Step(0, 0), Step(MFB(MFI_ML), MFB(MFI_ML));
        CK(U->grab == MFH_TRACK && U->grabRow == bar, "the bar is held (%d, %d)", U->grab, U->grabRow);
        g_paNext = g_paBody[0], g_paNextOn = 1, Step(MFB(MFI_ML), 0), CK(PaNextDoor() && RowIs("Strength") == bar + 3 && U->grabRow == bar + 3 && U->focus == bar + 3 && U->grab == MFH_TRACK, "three lines came above it: held still (%d of %d)", U->grabRow, bar + 3);
        PaNextOff(), Step(MFB(MFI_ML), 0), CK(U->grabRow == bar && U->focus == bar, "and went (%d of %d)", U->grabRow, bar), Step(0, 0), CK(U->grab == 0, "let go"), Close(), PaSet(PAV_STRENGTH, 3);
    }
    // the played being is gone while its page is open
    Snap(), CK(Take(0), "taken"), Open(MFP_ENEMIES), CK(RowIs("Back to Henry") > 0, "its page");
    PA_I(PF_MODE) = 0, Wait(200), CK(RowIs("What You Can Do") < 0 && !strcmp(P->rows[B0]->label, "Play As: Henry"), "it ended by itself: %s", P->rows[B0]->label), Close();
    PaByHand((WORD)6), g_paNow.task = NULL, Fresh(); g_paSites ? PaPlacesBack() : (void)0, PaFree(), Room(), InPlay(), Snap();
    // load and title while the page is open
    for (i = 0; i < 3; ++i) {
        CK(Take(0), "taken"), Open(MFP_ENEMIES);
        if (i == 0) G(0xFD5AA0) = 1; else if (i == 1) G(0x1236D4C) = 2; else G(0xFD5BB0) = 1;
        Step(0, 0), CK(g_paSt == PAS_COOL || g_paSt == PAS_OFF, "way %d: given back at once", i), Step(0, 0), State(i ? i == 1 ? "the title" : "a scene" : "a load");
        G(0xFD5AA0) = G(0xFD5BB0) = 0, G(0x1236D4C) = 6, Close(), Off("a way out under the page"), Fresh();
    }
    Open(MFP_ENEMIES), G(0xFD5A90) = 1, Wait(1200), State("Room 302"), CK(RowAct(PPA_NOBODY, 0) > 0, "nobody here"), Close(), InPlay();
    Open(MFP_ENEMIES), g_paDead = 1, Wait(100), State("after an error"), g_paDead = 0, Close();
}

static void TestLooks(void)  // a look without a name does not exist: never a line, never a pick, and the numbers of the others stay
{
    int i, k, n5 = 0, n9 = 0;
    Session(), InPlay(), Room(), Snap(), Open(MFP_ENEMIES);
    for (i = B0; i < P->n; ++i) {
        const int arg = P->rows[i]->arg & 0xFFFF;
        if (P->rows[i]->arg >> 16 != PPA_KIND) continue;
        CK(P->rows[i]->label[0] && P->rows[i]->label[0] != '?', "row %d has a name", i);
        if (arg >> 8 == 4) ++n5, CK((arg & 0xFF) == 3 && !strcmp(P->rows[i]->label, "Stand-in 5D"), "kind 5: look %d, %s", arg & 0xFF, P->rows[i]->label);
        if (arg >> 8 == 8) CK((arg & 0xFF) == (n9 ? 3 : 0), "kind 9: look %d", arg & 0xFF), ++n9;
    }
    CK(n5 == 1 && n9 == 2, "kind 5 once, kind 9 twice: %d, %d", n5, n9), Close();
    CK(!strcmp(PaWhy(PAA_TAKE_KIND, PA_ARG(4, 0)), kPaNow) && !strcmp(PaWhy(PAA_TAKE_KIND, PA_ARG(8, 2)), kPaNow) && strcmp(PaWhy(PAA_TAKE_KIND, PA_ARG(4, 3)), kPaNow), "the core refuses it too");
    for (k = 0; k < 4; ++k) {  // one that stands here: its own look, or the first the file has
        BYTE *const w = *(BYTE **)(g_foe[0] + 0x408);
        G(w + 0x20) = 5, *(short *)(g_foe[0] + 0x414) = 5, G(w + 0x40) = k == 3 ? 9 : k + 1;
        Session(), Open(MFP_ENEMIES), i = HereRow(0);
        CK(i > 0 && !strncmp(P->rows[i]->label, "Stand-in 5D, ", 13) && g_paBody[P->rows[i]->arg & 0xFFFF].look == 3, "it stands here with look %d: %s", G(w + 0x40), i > 0 ? P->rows[i]->label : "-"), Close();
    }
    Room();
}

static void TestBody(void)  // healing, the gauge, the belt
{
    float hp = 0;
    int k;
    Session(), InPlay(), Room();
    G(0xFD5BA0) = RG_P, G(RG_P + 0x1B0) = RG_P + 0xC0, GF(0x10A0F28) = 40.0f, GF(0x10A0F4C) = 100.0f, G(0x10A1C34) = 0, g_pcOn[PC_STEAL] = 1, g_pcSteal = 2, g_spHudFn = (DWORD)(ULONG_PTR)StubHud, *(BYTE *)0x1079C30 = 1;
    Snap();
    for (k = 0; k < 3; ++k) {
        const float dmg = 20.0f; DWORD d;
        memcpy(&d, &dmg, 4), g_heals = 0;
        if (k == 1) CK(Take(0), "taken"), PA_F(PF_HEALTH) = 25.0f;
        PcHitDamage(g_foe[3], g_hp[3], d, NULL);
        CK(g_heals == (k != 1), "%s: Life Steal heals %d", k == 1 ? "a being" : "Henry", g_heals), GF(0x10A0F28) = 40.0f;
        CK(RgBusy() == (k == 1), "Regeneration waits: %d", RgBusy());
        CK(HudHp((const BYTE *)0x10A0F20, &hp) && fabsf(hp - (k == 1 ? 0.25f : 0.40f)) < 1e-5f, "the plus shows %g", hp);
        g_hudSilent = 0, g_hudOn = -1, HudStockCall(), CK(g_hudOn == (k != 1) && *(BYTE *)0x1079C30 == 1, "the game's belt and gauge: %d", g_hudOn);
        if (k == 1) PaAct(PAA_BACK, 0), Off("the body"), Fresh();
    }
    CK(GF(0x10A0F28) == 40.0f, "Henry's health as it was"), g_pcOn[PC_STEAL] = 0, InPlay();
}

static void TestHerPage(void)
{
    HMODULE h;
    int i;
    Session(), InPlay(), Room(), Snap();
    if ((h = Her("old")) == NULL) return;
    Open(MFP_ENEMIES), State("an older Eileen, On"), CK(!strcmp(P->rows[B0]->label, "Play As: Eileen") && HereRow(0) > 0 && !strcmp(MfRowWhy(P->rows[HereRow(0)]), "Switch to Henry first."), "on, and cannot be asked"), Close();
    g_her->on = g_her->want = 0, Open(MFP_ENEMIES), State("an older Eileen, Off"), CK(!strcmp(P->rows[B0]->label, "Play As: Henry") && !MfRowWhy(P->rows[HereRow(0)]), "off: Henry, and a being can be taken"), Close();
    HerGone(h), Session();
    if ((h = Her("new")) == NULL) return;
    Open(MFP_ENEMIES), State("Eileen"), CK(!strcmp(P->rows[B0]->label, "Play As: Eileen") && !MfRowWhy(P->rows[HereRow(0)]), "she is the one, and she can be asked"), Close();
    // a being from Eileen: the wait of the core on the page, the way back to her and to Henry
    g_her->gate = 0, Open(MFP_ENEMIES), Click(HereRow(0), 0.4f), Frames(5), CK(PaWaiting(), "she is asked");
    Open(MFP_ENEMIES), State("a being waits for Eileen"), CK(RowIs("Cancel") == B0 + 1, "cancel"), Wait(20000), CK(PaWaiting(), "the page may stay open"), Close(), Frames(30), CK(PaWaiting(), "that time does not count (%s)", g_mhSay);
    Open(MFP_ENEMIES), Key(MFI_KD), Aim(RowIs("Cancel")), Key(MFI_ENTER), Step(0, 0), CK(!PaWaiting() && RowIs("Cancel") < 0 && g_mhSt.st == MFS_OPEN, "cancelled, the page is right at once"), Close(), g_her->gate = 1, Frames(5), CK(g_her->on, "she is there");
    for (i = 0; i < 2; ++i) {
        Open(MFP_ENEMIES), Click(HereRow(0), 0.4f), Frames(6), CK(g_paSt == PAS_PLAY, "taken from her"), Open(MFP_ENEMIES), State("a being, Eileen before"), CK(RowIs("Back to Eileen") == B0 + 1 && RowIs("Back to Henry") == B0 + 2, "both ways back");
        Click(B0 + 1 + i, 0.4f), Off("back from her being"), Frames(6), CK(g_her->on == !i, "%s", i ? "Henry" : "Eileen again"), Fresh();
    }
    HerGone(h);
}

static void TestKinds(void)  // v3.92 MAKE: "All beings": made here, or behind the next door
{
    int i, k, n;
    MStubs(), Session(), MFresh(), Open(MFP_ENEMIES), i = RowKind("Stand-in 10A"), State("beings can be made");
    CK(i > 0 && !MfRowWhy(P->rows[i]) && P->rows[i]->arg >> 16 == PPA_KIND, "its line is live: %s", i > 0 && MfRowWhy(P->rows[i]) ? MfRowWhy(P->rows[i]) : "-");
    Click(i, 0.4f), CK(g_mhSt.st == MFS_CLOSED && g_paWishOn, "chosen: the menu closes"), Frames(4), CK(g_paSt == PAS_PLAY && PA_I(PF_TASK) && PaIsMade(ME), "and it is made");
    Open(MFP_ENEMIES), State("a made being"), CK(!strcmp(P->rows[B0]->label, "Play As: Stand-in 10A, 100 %"), "%s", P->rows[B0]->label), Close(), PaAct(PAA_BACK, 0), MClean("made by the page");
    for (n = i = 0; i < PaKindCount(); ++i) {  // each kind's blows have a line each, with the block's button
        PaKindInfo q; PaKindAt(i, &q);
        if (q.kind >= 20 || !PaLookName(i, 0)) continue;
        MFresh(), CK(MTake(q.kind), "kind %d", q.kind), Open(MFP_ENEMIES);
        for (n = k = 0; k < P->n; ++k) n += P->rows[k]->arg >> 16 == PPA_STRIKE;
        CK(n == q.attacks, "kind %d: %d lines for %d blows", q.kind, n, q.attacks), Close(), PaAct(PAA_BACK, 0), MClean("blows");
    }
    MFresh(), CK(MTake(1), "kind 1"), Open(MFP_ENEMIES), i = RowAct(PPA_STRIKE, 0), CK(i == RowIs("What You Can Do") + 1 && !strcmp(P->rows[i]->label, "A: Attack 0") && !strcmp(P->rows[i]->help, "Attack 0. Space or left mouse."), "'%s' '%s'", P->rows[i]->label, P->rows[i]->help);
    Click(i, 0.4f), CK(g_mhSt.st == MFS_OPEN && !strcmp(g_mhSay, P->rows[i]->help), "it only says it: %s", g_mhSay), Close(), PaAct(PAA_BACK, 0), MClean("blow");
    // not here: the page says so and stays
    for (k = 0; k < 2; ++k) {
        MFresh(), g_fHere[10] = 0, ++g_paLoadN, Open(MFP_ENEMIES), Click(RowKind("Stand-in 10A"), 0.4f);
        CK(g_mhSt.st == MFS_OPEN && !g_paWishOn && !strcmp(g_mhSay, kPaDoor), "behind the next door: %s", g_mhSay);
        CK(P->kind[B0 + 1] == MF_HEAD && !strcmp(P->rows[B0 + 1]->label, "Stand-in 10A comes behind the next door.") && RowIs("Cancel") == B0 + 2 && !MfRowWhy(P->rows[B0 + 2]) && !strcmp(P->rows[B0]->label, "Play As: Henry") && !strcmp(P->rows[B0 + 2]->help, "Stand-in 10A: stay as you are instead."), "the heading and Cancel: %s", P->rows[1]->label), State("behind the next door");
        if (!k) PaNextOff(), Step(0, 0), CK(RowIs("Cancel") < 0, "the wish is over by itself: the page is built again"), Click(RowKind("Stand-in 10A"), 0.4f), CK(RowIs("Cancel") == B0 + 2, "and wished for again");
        if (!k) { Click(B0 + 2, 0.4f), Step(0, 0), CK(g_mhSt.st == MFS_OPEN && !PaNextDoor() && RowIs("Cancel") < 0, "cancelled: %s", g_mhSay), Close(), Door(4, 3, 0, 2), Frames(8), CK(g_paSt == PAS_OFF, "nobody comes"); }
        else { Close(), Door(4, 3, 0, 2), Frames(8), CK(g_paSt == PAS_PLAY && PaIsMe(ME), "there it is"), PaAct(PAA_BACK, 0), MClean("behind the door"); }
    }
    g_enmInstalled = g_filesCan = 0, Lay(), Jump(0x56CC40, StubSound), Jump(0x4F8E60, StubNothing), Jump(0x52D1D0, StubHeal);
    memset((void *)TP_BASE, 0, TP_REC * g_tpN), Room(), InPlay(), Fresh(), Snap();
}
// v3.104.0 PLAYASFIX (F6): the rows of the real file, when it is here: a label fits its row (390 units at 24) and ends behind a whole word; as menurows_test.c WordW
static float WordW(const char *s, float h)
{
    static HDC dc; static HFONT f; SIZE z;
    if (!dc) {
        char n[64] = "";
        AddFontResourceExA("..\\third_party\\fonts\\EBGaramond\\EBGaramond[wght].ttf", FR_PRIVATE, 0);
        dc = CreateCompatibleDC(NULL), f = CreateFontA(-1000, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "EB Garamond"), SelectObject(dc, f);
        GetTextFaceA(dc, sizeof n, n), CK(!strcmp(n, "EB Garamond"), "the font is %s", n);
    }
    return GetTextExtentPoint32A(dc, s, (int)strlen(s), &z) ? (float)z.cx * h / 1000.0f : 1e9f;
}
static void TestReal(const char *path)
{
    float w, wl = 0, wh = 0; int i, j, k, n = 0; char t[PPG_LINE + 1];
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) { printf("  (no real file: not looked at)\n"); return; }
    CK(PaLoad(path, g_exeFile) == PAF_OK, "the real file");
    for (i = 0; i < PaKindCount(); ++i) {
        g_papN = 0, PaPStrikes(i), PaPMoves(i);
        for (j = 0; PaLookName(i, j) || j < 4; ++j) if (PaLookName(i, j)) PaPRow(MF_ITEM, PaLookName(i, j), "", PPA_KIND, j, 0);
        PaPCanDo(i, t), PaPRow(MF_ACTION, "What You Can Do", t, PPA_CAN, 0, 0);
        PaPRow(MF_ACTION, "Back to Eileen", PaPBackWords("You are Eileen again.", t, sizeof t), PPA_BACK, 0, 0);
        for (k = 0; k < g_papN; ++k, ++n) {
            const char *const l = g_papLabel[k], *const c = strstr(l, ": "), *full = c ? c + 2 : l, *h = g_papHelp[k];
            w = WordW(l, 24.0f), wl = w > wl ? w : wl, CK(w <= 390.0f && strlen(l) <= PPG_LABEL, "%s: %.0f units", l, w);
            if (g_papRow[k].arg >> 16 == PPA_STRIKE) CK(!strncmp(h, full, strlen(full)) && strchr(" .,", h[strlen(full)]), "'%s' ends inside a word of '%s'", l, h);
            w = WordW(h, 21.0f), wh = w > wh ? w : wh, CK(w <= 804.0f && (!h[0] || h[strlen(h) - 1] == '.'), "%s: %.0f units", h, w);  // (two lines)
        }
    }
    printf("  the real file: %d rows, the widest %.0f of 390 units, the widest line below %.0f\n", n, wl, wh);
    g_papN = 0;
}
static void Eng(void)  // the pure words and the ease
{
    {   // v3.92 MAKE: a blow's line
        static const unsigned char kA[4] = { 0, 57, 0, 0 }, kY[4] = { 3, 16, 2, 0 }, kLb[4] = { 4, 29, 255, 0 }, kNone[4] = { 255, 0, 255, 0 };
        char l[44], h[61];
        PaPStrike("Bite", kA, NULL, l, sizeof l, h, sizeof h), CK(!strcmp(l, "A: Bite") && !strcmp(h, "Bite. Space or left mouse."), "%s | %s", l, h);
        PaPStrike("Bite (only close)", kY, kLb, l, sizeof l, h, sizeof h), CK(!strcmp(l, "LB + Y: Bite (only close)") && !strcmp(h, "Bite (only close). Ctrl + Q or Ctrl + middle mouse."), "%s | %s", l, h);
        PaPStrike("A long name of a blow (and a long remark too)", kA, kLb, l, sizeof l, h, sizeof h), CK(!strcmp(l, "LB + A: A long name of a blow") && !strcmp(h, "A long name of a blow (and a long remark too). Ctrl + Space."), "%s | %s", l, h);
        PaPStrike("Bite", kNone, NULL, l, sizeof l, h, sizeof h), CK(!strcmp(l, "Bite") && !strcmp(h, "Bite."), "%s | %s", l, h);
    }
    char s[PPG_LINE + 2]; int i; float k;
    for (i = 0; i < 256; ++i) { s[0] = 0, PaPFlags(s, (unsigned)i, i % 12); PaPAdd(s, "walk"), PaPAdd(s, "a way with a very long name that never fits anywhere at all"), PaPEnd(s); CK(strlen(s) <= 60 && strlen(s) > 5 && !strstr(s, ", ,"), "flags %X: '%s'", i, s); }
    for (k = 1.0f, i = 0; i < 400; ++i) k = PaPEase(k, 0.04f, 0.0333f);
    CK(k == 0.04f && PaPEase(0.0f / 1.0f, 1.0f, 0) == 0.0f && PaPEase(1.0f, sqrtf(-1.0f), 1.0f) == 1.0f, "the ease ends exactly");
}

// ---------------------------------------------------------------- pictures
static FILE *g_o;
static void I32(int v) { fwrite(&v, 4, 1, g_o); }
static void Shot(const char *name)
{
    HstPick pick; HstLook look; MfView v; MfGeo g; int i; char n[32] = "";
    static const char *const kCap[MFK_N] = { "Enter", "Del", "Q", "E", "Esc", "H" };
    memset(&pick, 0, sizeof pick), pick.style = HSS_FLAT, pick.opacity = 1.0f, pick.bright = 0.7f;
    HstLookMake(&look, &pick, HBT_STOCK, 1.0f), look.cells = 1;
    memset(&v, 0, sizeof v), v.p = P, v.ui = U, v.an = &g_mhAn, v.g = &g, v.word = MhWord, v.note = g_mhSayT && (int)(g_mhSayT - g_now) > 0 ? g_mhSay : NULL;
    for (i = 0; i < MFK_N; ++i) v.cap[i] = kCap[i];
    MfLayoutPage(670, 900, 100, 0.5f, 0.5f, P->nDial, 0, &g);
    HstBegin(&g_b, g_mem, MF_VTX, 670, 900), MfPaint(&g_b, &look, HstFontNow(), &v);
    strncpy(n, name, 31), fputc('I', g_o), fwrite(n, 32, 1, g_o), I32(670), I32(900), I32(1), I32(0);
    I32(look.style), I32(look.vision), I32(look.grey), I32(0), I32(0), I32(670), I32(900), I32(g_b.nseg), I32(g_b.n);
    for (i = 0; i < g_b.nseg; ++i) I32(g_b.seg[i].tex), I32(g_b.seg[i].first), I32(g_b.seg[i].grey);
    fwrite(g_b.v, sizeof(HstVtx), (size_t)g_b.n, g_o);
}
static void Pictures(const char *out)
{
    static unsigned row[1024]; static unsigned char cov[1024]; DWORD n; int y;
    BYTE *font = PaReadWhole("..\\fonts\\EBGaramond.sh4font", 0x1000000, &n), *fd = PaReadWhole("fontdata_kr.bin", 0x1000000, &n);
    HMODULE h;
    if (!font || !fd || (g_o = fopen(out, "wb")) == NULL) { printf("no font, no picture\n"); return; }
    HstFontMeasure(font + 64 + 240, &g_hstFont), memcpy(g_hstFont.width, fd + *(unsigned *)(fd + 4) + 0x10, 0xE0), memcpy(g_hstFont.kern, fd + *(unsigned *)(fd + 4) + 0xF0, 0xE0);
    fwrite("HSTD", 4, 1, g_o), fputc('F', g_o);
    for (y = 0; y < 1024; ++y) HstFontRow(font + 64 + 240, y, cov), fwrite(cov, 1, 1024, g_o);
    fputc('A', g_o), I32(HSS_FLAT);
    for (y = 0; y < 1024; ++y) HstAtlasRow(HSS_FLAT, y, row), fwrite(row, 4, 1024, g_o);
    Session(), InPlay(), Room(), Size(670, 900, 100), Snap();
    Open(MFP_ENEMIES), Aim(HereRow(0)), Wait(500), g_mhSayT = 0, Shot("1_henry"), Aim(RowIs("Stand-in 3A")), Wait(500), Shot("1b_list"), Close();
    CK(Take(0), "taken"), PA_F(PF_HEALTH) = 64.0f, Open(MFP_ENEMIES), Aim(RowIs("What")), Wait(500), g_mhSayT = 0, Shot("3_dog"), Close(), PaAct(PAA_BACK, 0), Off("picture"), Fresh();
    MStubs(), MFresh(), g_fHere[10] = 0, ++g_paLoadN, Open(MFP_ENEMIES), Click(RowKind("Stand-in 10A"), 0.4f), Aim(RowIs("Cancel")), Wait(500), g_mhSayT = 0, Shot("6_next_door"), Close(), PaAct(PAA_BACK, 0);
    MFresh(), CK(MTake(3), "made"), Open(MFP_ENEMIES), Aim(RowAct(PPA_STRIKE, 0)), Wait(500), g_mhSayT = 0, Shot("7_made"), Close(), PaAct(PAA_BACK, 0), MClean("picture"), Lay(), Jump(0x56CC40, StubSound), Jump(0x4F8E60, StubNothing), Jump(0x52D1D0, StubHeal), g_enmInstalled = g_filesCan = 0, memset((void *)TP_BASE, 0, TP_REC * g_tpN), Room(), InPlay(), Fresh(), Snap();
    h = Her("new"), Open(MFP_ENEMIES), Aim(HereRow(0)), Wait(500), g_mhSayT = 0, Shot("2_eileen");
    g_her->gate = 0, g_her->gateWhy = 5, Click(HereRow(0), 0.4f), Frames(5), Open(MFP_ENEMIES), Aim(B0 + 1), Wait(500), g_mhSayT = 0, Shot("4_waiting"), Close(), g_her->gate = 1, PaAct(PAA_BACK, 0), Frames(9), HerGone(h);
    Load("standin0.dat"), Session(), Open(MFP_ENEMIES), Aim(RowIs("No beings")), Wait(500), g_mhSayT = 0, Shot("5_empty"), Close();
    fputc('E', g_o), fclose(g_o);
}

static LONG WINAPI Died(EXCEPTION_POINTERS *e)
{
    const DWORD *sp = (const DWORD *)(ULONG_PTR)e->ContextRecord->Esp; int i, n;
    printf("FAIL: a fault: code %08lX at %p (address %08lX), page %d, row %d; calls:", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (DWORD)e->ExceptionRecord->ExceptionInformation[1], U->page, U->focus);
    for (i = n = 0; i < 400 && n < 12; ++i) if (sp[i] >= 0x30001000 && sp[i] < 0x30400000) printf(" %08lX", sp[i]), ++n;
    printf("\n");
    ExitProcess(3);
}
int main(int argc, char **argv)
{
    if (argc < 4 || strncmp(argv[argc - 1], "child", 5)) {  // (the block at 0x400000 is reserved by the parent, as in the core's test)
        int tries;
        for (tries = 0; argc >= 3 && tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[4 * MAX_PATH]; STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe), sprintf_s(cmd, sizeof cmd, "\"%s\" \"%s\" \"%s\" \"%s\" child", exe, argv[1], argv[2], argc > 3 ? argv[3] : "-");
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread), WaitForSingleObject(pi.hProcess, 300000), GetExitCodeProcess(pi.hProcess, &rc), CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("usage: <folder> <sh4.exe>, or the block at 0x400000 is not free\n"), 1;
    }
    SetUnhandledExceptionFilter(Died);
    setvbuf(stdout, NULL, _IONBF, 0);
    GetFullPathNameA(argv[1], sizeof g_dir, g_dir, NULL), g_exeFile = argv[2];
    g_exe = (HMODULE)0x400000, g_gateHooks = 1, g_mhOn = 1, g_hwnd = (HWND)(ULONG_PTR)1, g_iniFallback = 0;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini"), InitializeCriticalSection(&g_gpLock), g_mrTabsDone = 1;
    Lay(), Jump(0x56CC40, StubSound), Jump(0x4F8E60, StubNothing), Jump(0x52D1D0, StubHeal);
    Room(), InPlay(), Snap();
    memcpy(g_stock[0], (void *)0x534B2E, 5), memcpy(g_stock[1], (void *)0x4F0CD3, 5), memcpy(g_stock[2], (void *)0x53ED20, 6);
    MfRowsInit(), HudSetInit(), g_iniOther = 0;
    Eng();
    if (!strncmp(argv[3], "pic:", 4)) { Load("standin17.dat"), Pictures(argv[3] + 4); return g_bad != 0; }
    printf("the page\n"), TestPart(), g_iniOther = 0;
    printf("taking\n"), TestTakeByPage();
    printf("following\n"), TestFollow();
    printf("the looks\n"), TestLooks();
    printf("the body\n"), TestBody();
    printf("Eileen\n"), TestHerPage();
    printf("all beings\n"), TestKinds();
    printf("the real file\n"), TestReal("..\\..\\..\\playas_private\\i1_2026122602\\playas.dat");
    printf("an empty table\n"), Load("standin0.dat"), Session(), InPlay(), Room(), Snap(), Open(MFP_ENEMIES), State("an empty table");
    CK(P->n == B0 + 2 && !strcmp(MfRowWhy(P->rows[B0 + 1]), "This file holds no beings yet."), "one grey line: %d rows", P->n), Close(), Frames(5), CK(Same(), "and does nothing");
    CK(g_iniOther == 0, "no ini key was written: %d", g_iniOther);
    printf("%s: playas_page_test: %d checks, %d bad, %d states of the page\n", g_bad ? "FAIL" : "OK", g_n, g_bad, g_states);
    return g_bad != 0;
}
