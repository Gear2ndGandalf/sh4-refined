// menupv_test.c: v3.88 P: the samples of the HUD and subtitle rows with the whole mod source compiled in (as menurows_test.c: the game's memory
// 0x400000..0x1400000 is a blank block of this program's own, code = ret, taken before anything else; the game is never touched).
//   1. subtitles.inc SubExitFrame: the subtitle line beside the menu: when it is laid out, with which text, where, and what it leaves behind
//   2. menupv.inc: the picture of the game's gauge in its bank, and the values the samples read
//   3. menupv_sim.h: every sample, value, look and size stays in its box; the box beside the window
// With /DMENUPV_BASE only part 1 is built, on the sources before v3.88 (to see it fail there). Build and run: build_menupv_test.cmd
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path) { (void)sect, (void)key, (void)val, (void)path; return TRUE; }
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path) { (void)sect, (void)key, (void)path; strcpy_s(out, n, def ? def : ""); return (DWORD)strlen(out); }
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#include "../src/sh4windowmod.c"
static int g_bad, g_n;
static void Ck(int ok, int line, const char *f, ...) { va_list a; ++g_n; if (ok) return; if (++g_bad < 40) { printf("BAD line %d: ", line); va_start(a, f), vprintf(f, a), va_end(a), printf("\n"); } }
#define CK(c, ...) Ck((c) != 0, __LINE__, __VA_ARGS__)
#define M(a) (*(volatile int *)(a))

// ---------------------------------------------------------------- the game's text functions
static struct { int n, x, y, ha, va, lines; char text[80]; DWORD colour, alpha; } g_lay;
static int g_layBoom;
static int __cdecl T_Layout(const BYTE *s, int x, int y, int ha, int va)
{
    int i = 2, o = 0;                          // (after 00 80)
    ++g_lay.n, g_lay.x = x, g_lay.y = y, g_lay.ha = ha, g_lay.va = va, g_lay.lines = 1, g_lay.colour = M(0x1261C14) & 0xFFFFFF, g_lay.alpha = (DWORD)M(0x1261C14) >> 24;
    for (; i < 78 && !(s[i] == 0xFF && s[i + 1] == 0xFF); ++i) if (s[i] == 0xFF && s[i + 1] == 0xFD) g_lay.text[o++] = '/', ++g_lay.lines, ++i; else g_lay.text[o++] = s[i] ? (char)(0x100 - s[i]) : ' ';
    g_lay.text[o] = 0;
    M(0x1261C28) = o * 8, M(0x1261C2C) = 20 * g_lay.lines, M(0x1261BF4) += o;
    if (g_layBoom) RaiseException(0xE0000001, 0, 0, NULL);
    return 0;
}
static void __cdecl T_Colour(DWORD c) { M(0x1261C14) = M(0x1261C18) = (int)((c & 0xFFFFFF) | (DWORD)M(0x1261C1C) << 24); }
static void __cdecl T_Alpha(DWORD a) { M(0x1261C1C) = (int)a; M(0x1261C14) = (int)((M(0x1261C14) & 0xFFFFFF) | a << 24); M(0x1261C18) = (int)((M(0x1261C18) & 0xFFFFFF) | a << 24); }
static void Jump(DWORD va, void *f) { BYTE *p = (BYTE *)(ULONG_PTR)va; p[0] = 0xE9; *(int *)(p + 1) = (int)((BYTE *)f - (p + 5)); }
static int RowOf(const char *label) { int i; for (i = 0; i < g_mhPage.n; ++i) if (!strcmp(g_mhRow[i]->label, label)) return i; return -1; }
static void Menu(int page, const char *row)     // the open menu, that row chosen
{
    g_mhOn = 1, g_mhOff = 0, g_mhSt.st = MFS_OPEN, g_mhSt.started = 1, g_mhUi.page = page, g_mhUi.hide = 0, MfPageBuild(page), MhLoad(1), g_mhUi.focus = RowOf(row);
    CK(g_mhUi.focus >= 0, "no row %s", row);
}
static int Frame1(void) { g_lay.n = 0, g_subRN = 0, M(0x1261BF4) = 0; SubExitFrame(); return g_lay.n; }
static void TestSub(void)
{
    static const struct { int w, h, size; } kS[9] = { { 1280, 720, 100 }, { 1920, 1080, 100 }, { 3440, 1440, 100 }, { 5120, 1440, 100 }, { 960, 720, 100 }, { 640, 480, 100 }, { 1280, 720, 125 }, { 1280, 720, 150 }, { 960, 720, 150 } };
    int i, k, x0;
    BYTE *font = (BYTE *)0x700000;
    Jump(0x557660, T_Layout), Jump(0x556A90, T_Colour), Jump(0x556AE0, T_Alpha);
    memset(font, 10, 0x200), memset(font + 0xF0, 0, 0xF0), M(0x1261B98) = (int)(ULONG_PTR)font, *(float *)0x1261C20 = 2.5f;
    g_subOn = 1, SubtitlesInstall(), g_subOn = 1;  // (the sites are not the game's here: only its texts are made)
    for (k = 0; k < SUB_N; ++k) g_sub[k] = kSubStock[k];
    M(0x5D524C) = 1280, M(0x5D5250) = 720, g_mhSize = 100, M(0x1236D4C) = 6;
    M(0x1261C14) = 0x11223344, M(0x1261C18) = 0x55667788, M(0x1261C1C) = 0x12;
    Menu(MFP_SETTINGS, "Subtitle Size");
    CK(Frame1() == 1 && !strcmp(g_lay.text, "Subtitles look like this.") && g_lay.y == 424 && g_lay.va == 2 && g_lay.alpha == 0x80 && g_lay.colour == 0x808080, "Subtitle Size: %d line(s) \"%s\" at %d, %d, colour %lX", g_lay.n, g_lay.text, g_lay.x, g_lay.y, g_lay.colour);
    CK(g_lay.x < 256 && g_lay.x > 0, "left of a window at the right: x %d", g_lay.x);
    CK(M(0x1261C14) == 0x11223344 && M(0x1261C18) == 0x55667788 && M(0x1261C1C) == 0x12, "the text's colours are the game's again");
    x0 = g_lay.x, g_mhUi.px = 0.0f, Frame1(); CK(g_lay.n == 1 && g_lay.x > 512 - x0 - 4 && g_lay.x > 256, "the window at the left: the line at the right (x %d, was %d)", g_lay.x, x0); g_mhUi.px = 1.0f;
    // every colour, with an effect set: the line stands still and keeps its edge
    Menu(MFP_SETTINGS, "Subtitle Colour");
    for (i = 0; i < kSubCount[SUB_COLOUR]; ++i) {
        g_sub[SUB_COLOUR] = i, g_sub[SUB_EDGE] = 2, g_sub[SUB_EFFECT] = SFX_EMBERS;
        CK(Frame1() == 1 && g_lay.colour == kSubRgb[i], "colour %d: %lX", i, g_lay.colour);
        CK(g_subRN == 1 && g_subR[0].edge == 2 && g_subR[0].fx == SFX_NONE && g_subR[0].p < 0.0f, "colour %d: %d range(s), its edge, no effect", i, g_subRN);
    }
    CK(g_sub[SUB_EFFECT] == SFX_EMBERS && !g_subExitOn, "the setting stays"); g_sub[SUB_EFFECT] = SFX_NONE, g_sub[SUB_EDGE] = 0;
    // only for its rows, only while the menu shows them, never over a real line or a film
    Menu(MFP_SETTINGS, "Subtitle Size"), CK(Frame1() == 1, "again");
    g_mhUi.focus = RowOf("Subtitle Size") + 4, CK(!Frame1(), "another row"), Menu(MFP_SETTINGS, "Subtitle Size");
    g_mhUi.hide = 1, CK(!Frame1(), "H"), g_mhUi.hide = 0;
    M(0x108CF60) = 7, CK(!Frame1(), "a real line is up"), M(0x108CF60) = 0;
    *(BYTE *)0x12A1DA6 = 1, CK(!Frame1(), "a film"), *(BYTE *)0x12A1DA6 = 0;
    g_subOn = 0, CK(!Frame1(), "the hooks are not in"), g_subOn = 1;
    CK(Frame1() == 1, "back"), g_mhSt.st = MFS_CLOSED, CK(!Frame1(), "the menu is closed");
    Menu(MFP_HUD, "Curse Meter"), CK(!Frame1(), "another page");
    // sizes and pictures: one line, two, one word; always whole in the free side
    for (i = 0; i < 9; ++i) for (k = 0; k < 4; ++k) {
        MfGeo g; float sx, w, px;
        M(0x5D524C) = kS[i].w, M(0x5D5250) = kS[i].h, g_mhSize = kS[i].size, g_sub[SUB_SIZE] = k, g_haveConsts = 1, g_scale2d = (float)kS[i].w / kS[i].h * 0.75f;
        Menu(MFP_SETTINGS, "Subtitle Size"), MhGeo(&g);
        CK(Frame1() == 1, "%d x %d", kS[i].w, kS[i].h);
        sx = kS[i].w / (512.0f * HwS()), w = (g_lay.lines == 2 ? 14 : (float)strlen(g_lay.text)) * 12.5f / 1.25f * kSubScale[k] * sx, px = 0.5f * kS[i].w + (g_lay.x - 256) * sx;
        CK(strlen(g_lay.text) == 8 || (px - 0.5f * w >= -1 && px + 0.5f * w <= g.win.x + 1), "%d x %d at %d %%, size %d: \"%s\" %.0f .. %.0f, window from %.0f", kS[i].w, kS[i].h, kS[i].size, k, g_lay.text, px - 0.5f * w, px + 0.5f * w, g.win.x);
        if (i < 4 && k == 1) CK(g_lay.lines == 1 && strlen(g_lay.text) == 25, "%d x %d: one line (\"%s\")", kS[i].w, kS[i].h, g_lay.text);
        if (i == 4 && k == 1) CK(g_lay.lines == 2 && g_lay.ha == 1 && !strcmp(g_lay.text, "Subtitles look/like this."), "4:3: two lines (\"%s\")", g_lay.text);
        if (i == 8) CK(!strcmp(g_lay.text, "Subtitle"), "4:3 at 150 %%: a word (\"%s\")", g_lay.text);
    }
    g_sub[SUB_SIZE] = 1, M(0x5D524C) = 1280, M(0x5D5250) = 720, g_mhSize = 100, g_scale2d = 4.0f / 3.0f;
#ifndef MENUPV_BASE
    Menu(MFP_SETTINGS, "Subtitle Size"), g_layBoom = 1, Frame1(), CK(!g_subPlain, "a fault"), g_layBoom = 0, CK(!Frame1(), "... none for the session");
#endif
    g_mhSt.st = MFS_CLOSED;
}
#ifndef MENUPV_BASE
// ---------------------------------------------------------------- the gauge's picture and the values
static BYTE *g_bank; static int g_loads, g_devLost;
static BYTE *__cdecl T_File(DWORD id) { return id == 0xF004F1DF ? g_bank : NULL; }
static void *__cdecl T_Load(void *bank, int part) { ++g_loads; return bank == g_bank && !part ? (void *)0x5678 : NULL; }
static int g_idle = 1; static int __cdecl T_Idle(int noWait) { return noWait == 1 && g_idle; }  // v3.88 MERGE: the read queue (0x573370 is a jump to 0x569520)
static HRESULT __stdcall T_Coop(void *d) { (void)d; return g_devLost ? 0x88760868 : 0; }
static void TestGauge(void)
{
    static const BYTE kLoad[8] = { 0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x44, 0x24, 0x08 };
    static void *vt[8]; static void *obj[1]; static BYTE mem[0x400], was[0x400], mem2[0x400];
    PvwSet s;
    vt[3] = (void *)T_Coop, obj[0] = vt, g_bank = NULL;
    Jump(0x5736D0, T_File), memcpy((void *)0x573370, "\xE9\xAB\x61\xFF\xFF", 5), Jump(0x569520, T_Idle);
    CK(!PvwGauge(obj) && !g_pvwOff, "not in memory: words");
    g_bank = mem, *(short *)mem = 1, *(DWORD *)(mem + 0x10) = 0x100, *(DWORD *)(mem + 0x14) = 0x180, *(WORD *)(mem + 0x100) = 256, *(WORD *)(mem + 0x104) = 256, *(DWORD *)(mem + 0x18C) = 0x40;
    CK(!PvwGauge(obj) && !g_loads, "not made yet, and the loader's bytes are not the game's: not called");
    *(DWORD *)(mem + 0x1C0 + 0x1C) = 0x1234, memcpy(was, mem, sizeof was), CK(PvwGauge(obj) == (void *)0x1234 && !g_loads, "made already: no call"), CK(!memcmp(was, mem, sizeof was), "the bank is only read");
    *(WORD *)(mem + 0x100) = 128, CK(!PvwGauge(obj), "another picture's size"), *(WORD *)(mem + 0x100) = 256;
    *(short *)mem = 0, CK(!PvwGauge(obj), "an empty bank"), *(short *)mem = 1;
    *(DWORD *)(mem + 0x1C0 + 0x1C) = 0; memcpy((void *)0x42ABF0, kLoad, 8);
    g_devLost = 1, CK(!PvwGauge(obj) && !g_loads, "a lost device: nothing is made"), g_devLost = 0;
    Jump(0x42ABF8, T_Load);
    Sleep(400), g_idle = 0, CK(!PvwGauge(obj) && !g_loads, "files are being read: nothing is made of a half-read bank");
    *(DWORD *)(mem + 0x1C0 + 0x1C) = 0x1234, CK(!PvwGauge(obj), "nor is its pointer believed"), *(DWORD *)(mem + 0x1C0 + 0x1C) = 0, *(DWORD *)(mem + 0x10) = 0xFFFFF0, CK(!PvwGauge(obj) && !g_pvwOff, "nor its offsets"), *(DWORD *)(mem + 0x10) = 0x100;
    g_idle = 1, CK(PvwGauge(obj) == (void *)0x5678 && g_loads == 1, "not made yet: the game's own loader makes it (%d call(s))", g_loads);
    // the music fills its buffers through the same queue: a bank that was seen whole stays good while it is asked for every frame
    *(DWORD *)(mem + 0x1C0 + 0x1C) = 0x1234, CK(PvwGauge(obj) == (void *)0x1234, "seen whole");
    g_idle = 0, CK(PvwGauge(obj) == (void *)0x1234, "the music reads: the gauge does not flicker");
    memcpy(mem2, mem, sizeof mem2), g_bank = mem2, CK(!PvwGauge(obj), "another bank while files are read: not believed");
    g_bank = mem, CK(!PvwGauge(obj), "nor the old place again after it");
    g_idle = 1, CK(PvwGauge(obj) == (void *)0x1234, "seen whole again"), Sleep(400), g_idle = 0, CK(!PvwGauge(obj), "not asked for a while: a load may have come between"), g_idle = 1;
    CK(!g_pvwOff && !PvwGauge(NULL), "no device");
    // who the ring belongs to
    g_hst[HUDR_STYLE] = HSS_FLAT, g_hb[HB_K_CURSE] = HB_CMV_WITH, g_hb[HB_K_BARS] = 1, g_hbx[HBX_OPAC] = 3, g_hbx[HBX_PLACE] = HBP_HUD;
    PvwRead(&s, MPV_CURSE, NULL); CK(!strcmp(s.tag, "EILEEN") && s.th[0] == 0.25f && s.th[2] == 0.70f && s.curse == HB_CMV_WITH && s.bars == 1 && s.list && fabsf(s.opac - 0.7f) < 0.001f && !s.gauge, "companion Eileen's ring; the rows' values");
    g_hbx[HBX_OPAC] = g_hbx[HBX_PLACE] = 0;
}
// ---------------------------------------------------------------- the drawing
static HstVtx g_v[MF_VTX];
static void TestDraw(void)
{
    static const float kTh[4][3] = { { 0.25f, 0.5f, 0.7f }, { 0.35f, 0.5f, 1.0f }, { 0.5f, 0.5f, 0.5f }, { 0.0f, 1.0f, 1.0f } };
    static const int kW[6] = { 640, 960, 1280, 1720, 2560, 5120 }, kH[6] = { 480, 720, 720, 720, 720, 1440 };
    float v[4], o[4]; int st[4], i, k, a, c, z, look, n;
    HstBatch b; HstLook l; HstPick p = { HSS_GLASS, HSC_RED, HSC_SILVER, HSC_SILVER, 1.0f, 0.7f }; PvwSet s;
    CK(PvwKind(1, 0, 1, 1) == MPV_CURSE && PvwKind(0, 1, 1, 0) == MPV_BARS && PvwKind(0, 0, 1, 0) == MPV_STOCK && PvwKind(0, 0, 1, 1) == MPV_HERS && PvwKind(0, 0, 0, 1) == MPV_PLUS, "the kinds");
    n = PvwStages(kTh[0], v, st); CK(n == 4 && v[0] == 0 && fabsf(v[1] - 0.3f) < 0.001f && fabsf(v[2] - 0.6f) < 0.001f && v[3] == 1 && st[3] == 3, "Eileen's four stages");
    n = PvwStages(kTh[1], v, st); CK(n == 4 && fabsf(v[1] - 0.4f) < 0.001f && v[2] > 0.5f && v[2] < 1 && v[3] == 1, "the player's");
    n = PvwStages(kTh[2], v, st); CK(n == 2 && st[1] == 3 && v[1] == 1, "marks at one place: %d", n);
    for (i = 0; i < 6; ++i) for (look = 0; look < 5; ++look) for (k = MPV_STOCK; k < MPV_N; ++k) for (a = 0; a < 3; ++a) for (z = 0; z < 4; ++z) {
        const float W = (float)kW[i], H = (float)kH[i], bw = (z == 0 ? 0.17f : z == 1 ? 0.33f : 0.56f) * H, bh = (z == 0 ? 0.24f : 0.142f) * H, x0 = 0.1f * W, y0 = 0.5f * H, S = W / H * 0.75f;
        float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f;
        memset(&s, 0, sizeof s), s.curse = s.bars = a, s.list = z == 3, s.opac = 1, s.tag = "EILEEN", memcpy(s.th, kTh[z], 12), s.hp = 0.25f * z + 0.25f, s.charge = z / 3.0f, s.fsK = 1, s.t = 3.3f * z, s.gauge = z == 1 ? NULL : (void *)0x1234;
        HstLookMake(&l, &p, look, 1.0f), l.cells = 1;
        HstBegin(&b, g_v, MF_VTX, W, H), HstClip(&b, x0, y0, x0 + bw, y0 + bh), PvwDraw(&b, &l, k, &s, x0, y0, x0 + bw, y0 + bh, W / (512 * (S > 1 ? S : 1)), H / 448), PvwLabel(&b, &l, k, x0, y0, x0 + bw, y0 + bh);
        for (c = 0; c < b.n; ++c) if (g_v[c].c) lx = min(lx, g_v[c].x), hx = max(hx, g_v[c].x), ly = min(ly, g_v[c].y), hy = max(hy, g_v[c].y);
        CK(b.n > 30 && !b.lost, "%s, value %d, look %d, %d x %d: %d vertices, %d lost", kPvwName[k], a, look, kW[i], kH[i], b.n, b.lost);
        CK(lx >= x0 - 1 && hx <= x0 + bw + 1 && ly >= y0 - 1 && hy <= y0 + bh + 1, "%s, value %d, look %d, box %d, %d x %d: %.0f..%.0f %.0f..%.0f in %.0f..%.0f %.0f..%.0f", kPvwName[k], a, look, z, kW[i], kH[i], lx, hx, ly, hy, x0, x0 + bw, y0, y0 + bh);
    }
    for (i = 0; i < 6; ++i) for (k = 100; k <= 150; k += 25) {
        MfGeo g; float win[4];
        MfLayoutPage(kW[i], kH[i], k, 1.0f, 0.5f, 3, 1, &g), win[0] = g.win.x, win[1] = g.win.y, win[2] = g.win.w, win[3] = g.win.h;
        if (PvwBeside((float)kW[i], (float)kH[i], win, g.u, 16.0f * kH[i] / 720, o)) CK(o[0] >= 0 && o[1] >= 0 && o[2] <= g.win.x && o[3] <= kH[i] && o[1] > g.win.y, "%d x %d at %d %%", kW[i], kH[i], k);
        else CK(0, "%d x %d at %d %%: no room beside the window (free %.0f)", kW[i], kH[i], k, g.win.x);
    }
    { const float win[4] = { 60, 0, 1160, 720 }; CK(!PvwBeside(1280, 720, win, 1, 16, o), "no room: none"); }
}
#endif
int main(int argc, char **argv)
{
    int k;
    if (argc < 2 || strcmp(argv[1], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32]; STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; DWORD rc = 1; void *m;
            GetModuleFileNameA(NULL, exe, sizeof exe), sprintf_s(cmd, sizeof cmd, "\"%s\" child", exe);
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            m = VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
            if (!m) { TerminateProcess(pi.hProcess, 9), CloseHandle(pi.hThread), CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread);
            if (WaitForSingleObject(pi.hProcess, 60000) == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 8);
            GetExitCodeProcess(pi.hProcess, &rc), CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    memset((void *)0x401000, 0xC3, 0x1BE000);
    M(0x1236D4C) = 6, M(0xFD5A84) = 2, M(0xFD5A90) = 4;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    for (k = 0; k < HUDR_N; ++k) g_hst[k] = kHudSetNew[k];
    MfRowsInit(), MfUiInit(&g_mhUi, 1.0f, 0.5f);
    TestSub();
#ifndef MENUPV_BASE
    TestGauge(), TestDraw();
#endif
    printf("menupv_test: %d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
