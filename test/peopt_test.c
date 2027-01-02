// v3.97.0 OPTIONS: Playable Eileen's rows in Options (src\peopt.inc, layout_sim.h pages 10 and 41): the real page builder, the real dynamic pages
// and the real SubScreen (cut out by peopt_slice.py) with fake records and a fake screen, against perows_stub.inc.
//  1. without her every page's built records are v3.96.0's (test\data\peo_pages_v3960.txt: this program's dump of v3.96.0's source; text ids and the
//     line getters are compared by their text: the pool hands out other numbers when it holds other texts);
//  2. with her the Player page and the folder's page, their words, greys, notes, "Custom", steps; 3. every way out settles once; 4. she goes away.
// build: test\build_peopt_test.cmd   (peopt_test.exe --dump FILE writes the dump; GOLD396 builds v3.96.0's source, which has no peopt.inc)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
static int g_fail, g_checks;
static void Check(int ok, int line, const char *f, ...)  // (an expression: a check can stand in a run of steps)
{
    va_list a;
    ++g_checks;
    if (ok) return;
    ++g_fail, printf("FAIL line %d: ", line), va_start(a, f), vprintf(f, a), va_end(a), printf("\n");
}
#define CHECK(c, ...) Check((c) != 0, __LINE__, __VA_ARGS__)
#include "layout_sim.h"
// ---------------------------------------------------------------- the stubs
static int __cdecl TBuzz(int id);
typedef int(__cdecl *Fn2)(int, int);
#define MSG_V53 53000
#define MSG_V73 0x7300
#define MSG_CAM0 54000
#define MSG_GP0 55000
#define MSG_OTHER 60000
enum { CAMT_ROWV0 = 0, GPM_V0 = 0, GP_OHK = 1, GP_VMAX = 4, OP_MAX = 3, OP_SHD = 1, OLT_T_DISPLAY = 0, OLT_T_CONTROLS, OLT_T_INTERFACE };
#define CU_NAME_MAX 65
#define WT_ARG_N 89
static char g_log[4096], g_pool[1200][128];
static int g_poolN;
static void Log(const char *f, ...) { va_list a; size_t n = strlen(g_log); va_start(a, f); if (n < 2000) _vsnprintf(g_log + n, 2000, f, a), g_log[n + 2000] = 0, strcat(g_log, "\n"); va_end(a); }
#define LogV Log
static void LogAnomaly(const char *t, const char *f, ...) { (void)t; CHECK(0, "an anomaly: %s", f); }
static int LogQuota(LONG *q, int n) { return ++*q <= n; }
static int Ol4Add(const char *s) { int i; for (i = 0; i < g_poolN; ++i) if (!strcmp(g_pool[i], s)) return MSG_OTHER + i; strcpy(g_pool[g_poolN], s); return MSG_OTHER + g_poolN++; }
static void Encode(BYTE *b, size_t n, const char *s) { size_t i, l = strlen(s); b[0] = 0, b[1] = 0x80; for (i = 0; i < l && i + 4 < n; ++i) b[2 + i] = s[i] == ' ' ? 0 : (BYTE)(0x100 - (BYTE)s[i]); b[2 + i] = b[3 + i] = 0xFF; }
static const void *OlFixDesc(const char *s) { return (const void *)(ULONG_PTR)(0x70000000 + Ol4Add(s)); }
static void FillRow(DWORD *r, const void *a, const void *b, const DWORD *v, int n, int label, const void *d) { r[0] = (DWORD)(ULONG_PTR)a, r[1] = (DWORD)(ULONG_PTR)b, r[2] = 0, r[3] = (DWORD)(ULONG_PTR)v, r[4] = (DWORD)n, r[5] = (DWORD)label, r[6] = (DWORD)(ULONG_PTR)d; }
static int g_olOn, g_lpage, g_pending = -1, g_pendingSlot = -1, g_subScreenOn = 1, g_pagesOn = 1, g_snapOn, g_shMenu, g_wtRowsBuilt, g_wtLineN, g_wtLineFull, g_ol4Used, g_ol4Full;
static volatile LONG g_subReq;
static int g_lpCount[LP_MAX], g_lpParent[LP_MAX], g_lpParentRow[LP_MAX], g_slotPage[3] = { 0, 1, 2 };
static short g_lcursor[LP_MAX];
static DWORD *g_lpTable[LP_MAX], g_lpTitle[LP_MAX];
static char g_iniPath[] = "none.ini";
static DWORD g_op0[OLS_N * 7], *g_opTable[OP_MAX] = { g_op0, g_op0, g_op0 }, g_exitRec[7] = { 0x100, 0x101, 0, 0x102, 1, 0x103, 0x104 };
static int g_opCount[OP_MAX] = { OLS_N, OLS_N, OLS_N };
#define OL4_N 432
#define FxRowInput 0x1111
#define ShRowInput 0x1112
#define SubRowInput 0x1113
#define OlSubDesc 0x1114
#define OlCamSwGet 0x1115
#define OlCamSwDesc 0x1116
#define R3DescFolder 0x1117
#define CnDsFine 0x1118
#define GpBackIn 0x1119
static DWORD g_fxStockIn = 0x1120, g_shStockIn = 0x1121;
static DWORD g_olCamSwIds[4], g_olOnOffIds[2], g_camIds[OL_CAM_N][4];
static int g_olCamSwD[2], g_olCamFixD[2], g_olCamD[OL_CAM_N], g_camN[OL_CAM_N], g_camCust[OL_CAM_N];
static const void *kOlCamIn[OL_CAM_N], *kOlCamGet[OL_CAM_N], *kOlCamDesc[OL_CAM_N];
static const DWORD g_olActIds[2] = { 0, 0 };
static const void *OlOpenFn(int lp) { return (const void *)(ULONG_PTR)(0x2000 + lp); }
static int OlFindSrc(int s, int *op, int *orow) { *op = 0, *orow = s; return s > 0 && s < OLS_N; }
static int OlSrcNew(int s, DWORD *r, const OlRowDef *d) { (void)s, (void)r, (void)d; return 0; }
static void OlSrcIn(int s, const void **a, const void **b) { *a = (const void *)(ULONG_PTR)(0x3000 + s), *b = NULL; }
static int CnRowFill(DWORD *r, const OlRowDef *d, const DWORD *act) { FillRow(r, (const void *)(ULONG_PTR)(0x4000 + d->arg), (const void *)0x4001, act, 1, d->label ? Ol4Add(d->label) : 0, NULL); return 1; }
static void CnBackRow(int lp, DWORD *r, int line) { (void)lp, (void)r, (void)line; }  // v3.119.0 APPLY
static int WtRowFill(DWORD *r, const OlRowDef *d) { (void)r, (void)d; return 0; }
static void VlWrapRow(DWORD *r, int k, const OlRowDef *d) { (void)r, (void)k, (void)d; }
static void VbInstall(void) {} static void WtTexts(void) {} static void CnTexts(void) {} static void OlAboutInit(void) {} static void VlBuilt(void) {}
static void SetLogicalPage(int lp) { g_lpage = lp; }
#define V373_HAVE_PACKS 1
#define V373_HAVE_PRESETS 1
#include "v373_iface.h"
static int PkPacksInput(int s) { (void)s; return 0; }
static int PkShownMore(void) { return 0; }
static void PkBindPage(int lp)  // packrows.inc's, as far as the slots go
{
    if (lp != LP_YCONTENT) return;
#ifdef PEO_S0
    DyHideSlots(1, PEO_S0 - 1);
#else
    DyHideSlots(2, DY_N0 - 1);
#endif
    g_dy[0].shown = 1;
    DySetText(0, "Packs", "p");
}
static int g_buzz, g_stepNext = -1, g_greyBuzz, g_loaded, g_loadedSlot, g_wCur;
static int __cdecl TBuzz(int id) { g_buzz += id == 0x9C44; return 0; }
static int StepValue(int v, int n) { const int s = g_stepNext; (void)v; g_stepNext = -1; return s < 0 ? -1 : s ? (1 + 1) % n : 0; }  // 0 = left, 1 = right
static int GreyRowBuzz(void) { if (g_stepNext >= 0) ++g_greyBuzz; g_stepNext = -1; return 0; }
#define REQ_BACK 0x200
#define REQ_JUMP 0x400
#define REQ_OPEN 0x100
static int GpOpen(int lp) { InterlockedExchange(&g_subReq, REQ_OPEN | lp); return 4; }
static int __cdecl SubScreen(BYTE *cfg);
static BYTE g_menu[0x200];
static int g_fade, g_cursorNext, g_t1092238[3];
#define PEO_MENU g_menu
#define PEO_FADE g_fade
#define PEO_CURSOR_NEXT g_cursorNext
static int T552470(void *w) { (void)w; return g_wCur; }
static void LoadSlot(int slot, int lp) { CHECK(g_lpTable[lp] && g_lpCount[lp] > 0, "page %d loaded with %d rows", lp, g_lpCount[lp]); g_loaded = lp, g_loadedSlot = slot, g_slotPage[slot] = lp, g_wCur = g_lcursor[lp]; *(int *)(g_menu + 0x38 * slot + 0x30) = g_wCur; }
#define FcClickOk() 1
#include "dynrows.inc"
#ifdef PEO_S0
#include "perows_stub.inc"
#endif
#include PEO_SLICE

// ---------------------------------------------------------------- reading what was built
static const char *Txt(DWORD id)
{
    static char b[4][128];
    static int n;
    char *o = b[n = (n + 1) & 3];
    const BYTE *t;
    int i = 0;
    if (id >= MSG_OTHER && id < (DWORD)(MSG_OTHER + g_poolN)) return g_pool[id - MSG_OTHER];
    if (id >= MSG_V73 && id < MSG_V73 + V73_N) {
        for (t = DyText((int)id) + 2; !(t[i] == 0xFF && t[i + 1] == 0xFF) && i < 120; ++i) o[i] = t[i] ? (char)(0x100 - t[i]) : ' ';
        o[i] = 0;
        return o;
    }
    sprintf(o, "#%lu", (unsigned long)id);
    return o;
}
static const char *Ptr(DWORD p)
{
    static char b[4][40];
    static int n;
    char *o = b[n = (n + 1) & 3];
    int k;
    if (p >= 0x70000000 && p < 0x70100000) { sprintf(o, "line"); return o; }
    for (k = 0; k < DY_N; ++k) {
        if (p == (DWORD)(ULONG_PTR)kDyIn[k]) { sprintf(o, "DyIn%d", k); return o; }
        if (p == (DWORD)(ULONG_PTR)kDyGet[k]) { sprintf(o, "DyGet%d", k); return o; }
        if (p == (DWORD)(ULONG_PTR)kDyDs[k]) { sprintf(o, "DyDs%d", k); return o; }
        if (p == (DWORD)(ULONG_PTR)g_dyValIds[k]) { sprintf(o, "DyVal%d", k); return o; }
    }
    if (p == (DWORD)(ULONG_PTR)g_olActIds) return "act";
    if (p == (DWORD)(ULONG_PTR)g_olCamSwIds) return "camsw";
    for (k = 0; k < OL_CAM_N; ++k) if (p == (DWORD)(ULONG_PTR)g_camIds[k]) { sprintf(o, "cam%d", k); return o; }
    sprintf(o, "%lX", (unsigned long)p);
    return o;
}
static char g_dump[400000];
static int g_dumpN;
static void Out(const char *f, ...) { va_list a; va_start(a, f); g_dumpN += _vsnprintf(g_dump + g_dumpN, sizeof g_dump - g_dumpN - 1, f, a); va_end(a); }
static void DumpPage(int lp)
{
    int r, i;
    Out("page %d rows %d parent %d row %d cursor %d", lp, g_lpCount[lp], g_lpParent[lp], g_lpParentRow[lp], g_lcursor[lp]);
    Out(" table %s title %s\n", g_lpTable[lp] ? "yes" : "no", g_lpCount[lp] ? Txt(g_lpTitle[lp]) : "-");
    for (r = 0; r < g_lpCount[lp]; ++r) {
        const DWORD *t = g_lpTable[lp] + 7 * r;
        Out("  kind %d arg %d src %d op %d,%d | %s %s %lu %s %lu", g_olKind[lp][r], g_olArg[lp][r], g_olSrc[lp][r], g_olOp[lp][r], g_olOr[lp][r], Ptr(t[0]), Ptr(t[1]), (unsigned long)t[2], Ptr(t[3]), (unsigned long)t[4]);
        Out(" | %s | %s | blue %d", Txt(t[5]), t[6] >= 0x70000000 && t[6] < 0x70100000 ? Txt(t[6] - 0x70000000) : Ptr(t[6]), OlBlue(lp, r));
        for (i = 0; i < 2 && g_olKind[lp][r] == OLK_DYN; ++i) Out(" | %s", Txt(((const DWORD *)(ULONG_PTR)t[3])[i]));
        Out("\n");
    }
    if (g_lpCount[lp]) Out("  end %lu\n", (unsigned long)g_lpTable[lp][7 * g_lpCount[lp]]);
}
static const char *Dump(void) { int lp; g_dumpN = 0; for (lp = 0; lp < LP_MAX; ++lp) DumpPage(lp); return g_dump; }
static void Fresh(void)  // the dll's start
{
    int s, k;
    for (s = 0; s < OLS_N; ++s) for (k = 0; k < 7; ++k) g_op0[7 * s + k] = k == 2 ? 0 : k == 4 ? 3 : 0x10000 * (k + 1) + s;
    for (k = 0; k < OL_CAM_N; ++k) g_camN[k] = 3, g_camCust[k] = -1, kOlCamIn[k] = (void *)(ULONG_PTR)(0x5000 + k), kOlCamGet[k] = (void *)(ULONG_PTR)(0x5100 + k), kOlCamDesc[k] = (void *)(ULONG_PTR)(0x5200 + k);
    g_poolN = 0, g_olOn = 0, g_snapOn = 0, g_lpage = 0, g_log[0] = 0;
    memset(g_lcursor, 0, sizeof g_lcursor);
    OlLayoutBuild();
}
static void Open(void)  // ResetPages, as far as the pages go
{
    memset(g_menu, 0, sizeof g_menu), *(int *)(g_menu + 0x108) = 1, g_fade = 0;
    memset(g_lcursor, 0, sizeof g_lcursor);
#ifdef PEO_S0
    PeoOpen();
    OlDyRefill(LP_YCONTENT);
#else
    OlDyRefill(LP_YCONTENT), OlDyRefill(LP_YC_MORE), OlDyRefill(LP_PRESETS), OlDyRefill(LP_PRESETS_MORE), OlDyRefill(LP_YC_PACK), OlDyRefill(LP_YC_PACK2);
#endif
    g_pending = -1, g_subReq = 0, g_snapOn = 1;
    SetLogicalPage(0), g_slotPage[0] = 0, g_slotPage[1] = 1, g_slotPage[2] = 2;
}
static int Go(LONG req) { g_subReq = req; *(int *)(g_menu + 0x108) = 4; return SubScreen(g_menu + 0xB0); }

#ifndef PEO_S0
int main(int argc, char **argv) { FILE *f; Fresh(), Open(), Dump(); f = argc > 2 ? fopen(argv[2], "wb") : NULL; if (!f) return 2; fwrite(g_dump, 1, g_dumpN, f), fclose(f); printf("v3.96.0: %d bytes\n", g_dumpN); return g_fail != 0; }
#else
static char *ReadAll(const char *p)
{
    FILE *f = fopen(p, "rb");
    static char *b;
    long n;
    if (!f) { printf("cannot open %s\n", p); exit(2); }
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    b = (char *)calloc(1, n + 1), fread(b, 1, n, f), fclose(f);
    return b;
}
static char *g_gold;
// v3.98.0 JOIN: what v3.98.0 changes in the dump of v3.96.0, exactly: page 25 (Eileen's Body) has the four rows of kEbNew, in this order, right before its
// Back; and the stand-in of a kind 8 row is numbered from OLS_N, which was PEO_OLD_N. Nothing else: every other line is compared letter by letter.
#define PEO_OLD_N 166
static const int kEbNew[] = { OLS_EB_ARM, OLS_EB_ARMNEAR, OLS_EB_ARMDELAY, OLS_EB_PAD };
// v3.100.0 HENRY: and page 17 (Henry's Body) has the row Henry's Hand right before its Back.
#define EB_ADDED (sizeof kEbNew / sizeof kEbNew[0])
static int StandIn(char *o, int s) { return sprintf(o, "| %X %X 0 %X 3 | #%d | %X |", 0x10000 + s, 0x20000 + s, 0x40000 + s, 0x60000 + s, 0x70000 + s); }  // (Fresh's record of the source s)
// v3.100.0 FOCUS: and page 14 (Depth of Field) has Focus Radius right before its Back
// v3.119.0: page 7 in the pause menu's order: the row Storage Chest stands behind Load Game, and the folder's line is a new one
static const char *Gold119(void)
{
    static char b[420000];
    char *at = strstr(g_gold, "  kind 1 arg 0 src 35 "), *end;
    const char *was = "The pause Extra Menu's entries, and save banks.", *d;
    size_t chest, rest;
    if (!at) return g_gold;
    chest = strcspn(at, "\n") + 1, end = at + chest;
    end += strcspn(end, "\n") + 1, end += strcspn(end, "\n") + 1;  // behind Save Game, Load Game
    rest = (size_t)(end - at) - chest;
    memcpy(b, g_gold, (size_t)(at - g_gold));
    memcpy(b + (at - g_gold), at + chest, rest), memcpy(b + (at - g_gold) + rest, at, chest);
    strcpy(b + (end - g_gold), end);
    if ((d = strstr(b, was)) != NULL) {
        char *const p = b + (d - b);
        memmove(p + strlen(OLW_INTERFACE_PAUSE_MENU_D), p + strlen(was), strlen(p + strlen(was)) + 1), memcpy(p, OLW_INTERFACE_PAUSE_MENU_D, strlen(OLW_INTERFACE_PAUSE_MENU_D));
    }
    return b;
}
static char *Expected(void)  // v3.96.0's dump with these changes
{
    static char out[420000];
    const char *a = Gold119();
    int n = 0, on25 = 0, on17 = 0, on14 = 0, on2 = 0, on20 = 0, on28 = 0;  // v3.100.0 JOIN  // v3.112.0 TITLE: and page 2 (Interface) has Title Menu right before Start-Up; LSH: page 20 (Environment) Lantern Shadows right behind Lantern
    size_t i, len;
    while (*a) {
        char x[600], was[80], now[80], *q;
        len = strcspn(a, "\n"), memcpy(x, a, len), x[len] = 0, a += len + (a[len] != 0);
        // v3.115.0 X1: page 39 (Custom Content) has no Cheats row, its folder row a new line, and page 43 (Cheats opened it) is unused as 44 is
        if ((q = strstr(x, " | Your packs from Content Manager, and their cheats. | ")) != NULL) {
            char y[600];
            strcpy(y, q + strlen(" | Your packs from Content Manager, and their cheats.")), sprintf(q, " | " OLW_GAMEPLAY_CUSTOM_CONTENT_D "%s", y);
        }
        if (!strncmp(x, "page 39 rows 3 ", 15)) x[13] = '2';
        // v3.119.0: page 7 (Interface > Pause Menu) has no Eileen row any more
        if (!strncmp(x, "page 7 rows 8 ", 14)) x[12] = '7';
        if (sscanf(x, "  kind 1 arg 0 src %d ", &i) == 1 && i == OLS_EM5) continue;
        if (!strncmp(x, "  kind 11 arg 1 ", 16)) continue;
        if (!strncmp(x, "page 43 ", 8)) {
            n += sprintf(out + n, "page 43 rows 0 parent -1 row -1 cursor 0 table no title -\n");
            while (*a == ' ') a += strcspn(a, "\n") + 1;
            continue;
        }
        {   // v3.103.0 CH: page 45 (Chances) has Save Preset (arg 25) after Preset: its folders open one row lower, the rows without a value text are one number on
            int g, rw, at;
            if (!strncmp(x, "page 45 rows 6 ", 15)) x[13] = '7';
            if (sscanf(x, "page %d rows %*d parent 45 row %d%n", &g, &rw, &at) == 2) { char y[600]; strcpy(y, x + at), q = strstr(x, " parent 45 row "), sprintf(q, " parent 45 row %d%s", rw + 1, y); }
            // v3.112.0 TITLE: the folders of page 2 that stood behind Start-Up (its row 6) stand one row lower
            if (sscanf(x, "page %d rows %*d parent 2 row %d%n", &g, &rw, &at) == 2 && rw >= 6) { char y[600]; strcpy(y, x + at), q = strstr(x, " parent 2 row "), sprintf(q, " parent 2 row %d%s", rw + 1, y); }
            if (sscanf(x, "  kind 12 arg %d src 0 op -1,-1 | %*X%n", &g, &at) == 1 && g >= 25) { char y[600]; strcpy(y, x + at), sprintf(x, "  kind 12 arg %d src 0 op -1,-1 | %X%s", g + 1, 0x4001 + g, y); }
        }
        if (!strncmp(x, "page ", 5)) {
            on25 = !strncmp(x, "page 25 rows 6 ", 15), on17 = !strncmp(x, "page 17 rows 7 ", 15);
            if (on17) { n += sprintf(out + n, "page 17 rows 8 %s\n", x + 15); continue; }
            if (on25) { n += sprintf(out + n, "page 25 rows %d %s\n", 6 + (int)EB_ADDED, x + 15); continue; }
            on14 = !strncmp(x, "page 14 rows 3 ", 15);
            if (on14) { n += sprintf(out + n, "page 14 rows 4 %s\n", x + 15); continue; }
            on2 = !strncmp(x, "page 2 rows 10 ", 15);
            if (on2) { n += sprintf(out + n, "page 2 rows 11 %s\n", x + 15); continue; }
            on20 = !strncmp(x, "page 20 rows 8 ", 15);
            if (on20) { n += sprintf(out + n, "page 20 rows 11 %s\n", x + 15); continue; }
            on28 = !strncmp(x, "page 28 rows 7 ", 15);  // v4.7.0 HDBAR: HUD > Colours: + Charge Effect, before Belt Colours
            if (on28) { n += sprintf(out + n, "page 28 rows 8 %s\n", x + 15); continue; }
        }
        if (on25 && !strncmp(x, "  kind 7 ", 9))
            for (i = 0; i < EB_ADDED; ++i) StandIn(now, kEbNew[i]), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", kEbNew[i], (signed char)kEbNew[i], now);
        if (on14 && !strncmp(x, "  kind 7 ", 9))
            StandIn(now, OLS_DOFRAD), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", OLS_DOFRAD, (signed char)OLS_DOFRAD, now);
        if (on2 && sscanf(x, "  kind 1 arg 0 src %d ", &i) == 1 && i == OLS_STARTUP) StandIn(now, OLS_TITLEMENU), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", OLS_TITLEMENU, (signed char)OLS_TITLEMENU, now);
        if (on20 && sscanf(x, "  kind 1 arg 0 src %d ", &i) == 1 && i == OLS_SPDUR) for (i = OLS_LANRANGE; i <= OLS_LANBRIGHT; ++i) StandIn(now, i), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", i, (signed char)i, now);  // v4.7.0 BARS
        if (on20 && sscanf(x, "  kind 1 arg 0 src %d ", &i) == 1 && i == OLS_SPDUR) StandIn(now, OLS_LANPASS), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", OLS_LANPASS, (signed char)OLS_LANPASS, now);
        if (on28 && sscanf(x, "  kind 1 arg 0 src %d ", &i) == 1 && i == OLS_HUDBELT) StandIn(now, OLS_HUDSFX), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", OLS_HUDSFX, (signed char)OLS_HUDSFX, now);
        if (on17 && !strncmp(x, "  kind 7 ", 9)) StandIn(now, OLS_HB_HAND), n += sprintf(out + n, "  kind 1 arg 0 src %d op 0,%d %s blue 0\n", OLS_HB_HAND, (signed char)OLS_HB_HAND, now);
        StandIn(was, PEO_OLD_N - 1), StandIn(now, OLS_N - 1);  // (the last record)
        if (!strncmp(x, "  kind 8 ", 9) && (q = strstr(x, was)) != NULL) { n += sprintf(out + n, "%.*s%s%s\n", (int)(q - x), x, now, q + strlen(was)); continue; }
        n += sprintf(out + n, "%s\n", x);
        if (!strncmp(x, "  kind 12 arg 11 ", 17)) n += sprintf(out + n, "  kind 12 arg 25 src 0 op -1,-1 | 4019 4001 0 act 1 | Save Preset | 0 | blue 0\n");  // v3.103.0 CH
    }
    return out;
}
// v3.106.0 CHP: the Randomizer, Chances and the pages under it are new (chpwalk_test, layout_sim_test have them): left out of the comparison, by number
// v3.109.0 OPT: on every page the blue rows now stand first, in their old order: the same turn on v3.96.0's dump (and the row a child
// page names in its parent moves with it)
static void BlueFirst(char *d)
{
    static char out[420000], line[400][700];
    static int isRow[400], blue[400], map[64][16];
    int n = 0, pass;
    char *p = d;
    size_t len;
    memset(map, -1, sizeof map);
    while (*p && n < 400 * 4) {  // pass 0: the turn of each page's rows
        static char blu[16][700], wht[16][700];
        static int bo[16], wo[16];
        int lp = -1, nb = 0, nw = 0, k = 0, i;
        if (sscanf(p, "page %d ", &lp) != 1) break;
        p += strcspn(p, "\n") + 1;
        for (; !strncmp(p, "  kind ", 7); p += len + 1, ++k) {
            len = strcspn(p, "\n");
            if (strstr(p, " | blue 1") && strstr(p, " | blue 1") < p + len) memcpy(blu[nb], p, len), blu[nb][len] = 0, bo[nb++] = k;
            else memcpy(wht[nw], p, len), wht[nw][len] = 0, wo[nw++] = k;
        }
        for (i = 0; i < nb; ++i) map[lp][bo[i]] = i;
        for (i = 0; i < nw; ++i) map[lp][wo[i]] = nb + i;
        if (!strncmp(p, "  end ", 6)) p += strcspn(p, "\n") + 1;
    }
    for (pass = 0, p = d, n = 0; *p;) {  // pass 1: written again
        static char blu[16][700], wht[16][700];
        int lp, rows, par, row, at = 0, nb = 0, nw = 0, i;
        if (sscanf(p, "page %d rows %d parent %d row %d%n", &lp, &rows, &par, &row, &at) != 4) break;
        len = strcspn(p, "\n");
        if (par >= 0 && par < 64 && row >= 0 && row < 16 && map[par][row] >= 0) row = map[par][row];
        n += sprintf(out + n, "page %d rows %d parent %d row %d%.*s\n", lp, rows, par, row, (int)(len - at), p + at);
        for (p += len + 1; !strncmp(p, "  kind ", 7); p += len + 1) {
            char *const b = strstr(p, " | blue 1");
            len = strcspn(p, "\n");
            if (b && b < p + len) memcpy(blu[nb], p, len), blu[nb++][len] = 0;
            else memcpy(wht[nw], p, len), wht[nw++][len] = 0;
        }
        for (i = 0; i < nb; ++i) n += sprintf(out + n, "%s\n", blu[i]);
        for (i = 0; i < nw; ++i) n += sprintf(out + n, "%s\n", wht[i]);
        if (!strncmp(p, "  end ", 6)) len = strcspn(p, "\n"), n += sprintf(out + n, "%.*s\n", (int)len, p), p += len + 1;
    }
    strcpy(d, out);
}
static int NewPage(const char *s) { int lp; return sscanf(s, "page %d ", &lp) == 1 && (lp == LP_RANDO || lp == LP_FREE23 || (lp >= LP_CHANCES && lp <= LP_ENEMYSP) || lp == LP_HDPICS || lp == LP_WIDESCREEN /* v4.7.0 HDBAR */); }
static void Same(const char *when, int skipPlayer)  // the dump against v3.96.0's; skipPlayer: pages 10 and 41 are hers
{
    char *exp = Expected();
    const char *a, *b;
    int line = 0, skip = 0, bad = 0;
    BlueFirst(exp), a = exp, b = Dump();  // v3.109.0 OPT
    for (;;) {
        char x[600], y[600];
        size_t n;
        if (!strncmp(a, "page 10 ", 8) || !strncmp(a, "page 41 ", 8)) skip = skipPlayer; else if (!strncmp(a, "page ", 5)) skip = NewPage(a);
        if (skip) {
            while (*a) { a = strchr(a, '\n') + 1; if (!strncmp(a, "page ", 5)) break; }
            while (*b) { b = strchr(b, '\n') + 1; if (!strncmp(b, "page ", 5)) break; }
            skip = 0;
            continue;
        }
        if (!*a || !*b) break;
        n = strcspn(a, "\n"), memcpy(x, a, n), x[n] = 0, a += n + 1;
        n = strcspn(b, "\n"), memcpy(y, b, n), y[n] = 0, b += n + 1;
        ++line;
        if (strcmp(x, y) && ++bad <= 3) CHECK(0, "%s: line %d\n   v3.96.0: %s\n   now:     %s", when, line, x, y);
    }
    CHECK(!*a && !*b && line > 200 && !bad, "%s: every built record is v3.96.0's (%d lines, %d differ)", when, line, bad);
}
static int RowOf(int lp, int slot) { int r; for (r = 0; r < g_lpCount[lp]; ++r) if (g_olKind[lp][r] == OLK_DYN && g_olArg[lp][r] == slot) return r; return -1; }
static const char *Label(int lp, int r) { return Txt(g_lpTable[lp][7 * r + 5]); }
static const char *Value(int lp, int r) { const DWORD *t = g_lpTable[lp] + 7 * r; return Txt(((const DWORD *)(ULONG_PTR)t[3])[((int(__cdecl *)(void))(ULONG_PTR)t[1])()]); }
static const char *Line(int lp, int r) { return Txt((DWORD)((int(__cdecl *)(void))(ULONG_PTR)g_lpTable[lp][7 * r + 6])()); }
static int Press(int lp, int slot, int right) { const int r = RowOf(lp, slot); int rc; if (r < 0) return -1; g_stepNext = right; rc = ((int(__cdecl *)(BYTE *, int))(ULONG_PTR)g_lpTable[lp][7 * r])(g_menu + 0xB0, 2); PeoFrame(lp); return rc; }
static void Player(void) { Open(); CHECK(Go(REQ_JUMP | LP_GAMEPLAY) == 1 && Go(REQ_OPEN | LP_PLAYER) == 1 && g_lpage == LP_PLAYER, "to the Player page"); PeoFrame(LP_PLAYER); }
static void Settled(int no, int yes, const char *w) { CHECK(g_psSettled[0] == no && g_psSettled[1] == yes, "%s: settle(0) %d (want %d), settle(1) %d (want %d)", w, g_psSettled[0], no, g_psSettled[1], yes); g_psSettled[0] = g_psSettled[1] = 0; }
static void Back0(void) { int i; g_psOn = 1, g_psShown = 0x1FFF, g_psWhy = g_psNote = g_psRefuse = g_psFail = 0; for (i = 0; i < PS_N; ++i) g_psV[i] = g_psIni[i] = kPsRow[i].def; g_psSettled[0] = g_psSettled[1] = 0; g_peoPend = 0; }

static void TestWithout(void)
{
    g_psOn = 0;
    Fresh();
    Open(), Same("without her", 0);
    CHECK(strstr(g_log, "0 left out") != NULL, "the layout line: nothing left out: %s", g_log);
    CHECK(Go(REQ_JUMP | LP_GAMEPLAY) == 1 && Go(REQ_OPEN | LP_PLAYER) == 1 && g_lpCount[LP_PLAYER] == 5, "the Player page has its five rows");
    PeoFrame(LP_PLAYER), PeoFrameEnd();
    Go(REQ_BACK);
    CHECK(g_lpage == LP_GAMEPLAY && !g_peoPend && !PeoChanged(), "nothing held, nothing changed");
    CHECK(g_t1092238[2] == g_lpParentRow[LP_PLAYER], "Back lands on the Player row");
    Settled(0, 0, "without her");
    Back0();
    g_psShown = 0;  // she is there, but every row is ours
    Fresh(), Open(), Same("no row to show", 0);
    Back0();
}
static void TestWith(void)
{
    static const char *const kP[] = { "Eileen", "Play As", "Companion", "Skip Scenes", "Skip Movies", "Skip Peepholes" };
    static const char *const kF[] = { "Outfit", "Blood", "Condition", "Grace Period", "Eileen", "Eileen In Scenes", "Eileen In Endings", "Fits" };
    static const char *const kV[] = { "Casual", "Bloody", "Healthy", "Both", "Hidden", "On", "On", "On" };
    int i, r;
    Back0(), Fresh(), Open(), Same("with her, the other pages", 1);
    Player();
    CHECK(g_lpCount[LP_PLAYER] == 11 && g_lpCount[LP_PEILEEN] == 9, "11 and 9 rows (%d, %d)", g_lpCount[LP_PLAYER], g_lpCount[LP_PEILEEN]);
    for (i = 0; i < 6; ++i) CHECK(!strcmp(Label(LP_PLAYER, i ? 4 + i : 0), kP[i]), "Player row %d: %s", i ? 4 + i : 0, Label(LP_PLAYER, i ? 4 + i : 0));
    CHECK(g_olKind[LP_PLAYER][10] == OLK_BACK && OlBlue(LP_PLAYER, 0) && !OlBlue(LP_PLAYER, 5) && !OlBlue(LP_PLAYER, 1) && !strcmp(Line(LP_PLAYER, 0), OLW_PLAYER_EILEEN_D), "Back last, the folder blue, its line");
    CHECK(!strcmp(Value(LP_PLAYER, 5), "Henry") && !strcmp(Line(LP_PLAYER, 5), "Who you are. The change waits for a safe moment."), "Play As: %s, %s", Value(LP_PLAYER, 5), Line(LP_PLAYER, 5));
    CHECK(g_dy[24].grey && g_dy[25].grey && !g_dy[23].grey && !strcmp(Line(LP_PLAYER, RowOf(LP_PLAYER, 24)), "Needs Skip Scenes On"), "Skip Movies grey, its reason: %s", Line(LP_PLAYER, RowOf(LP_PLAYER, 24)));
    // a step: at once, held, yellow; the greys follow
    Press(LP_PLAYER, 24, 1);
    CHECK(g_greyBuzz == 1 && g_psSets == 0, "a grey row buzzes and sets nothing");
    Press(LP_PLAYER, 23, 1);
    CHECK(g_psV[8] == 1.0f && g_psIni[8] == 0.0f && g_dy[23].yellow && !g_dy[24].grey && !g_dy[25].grey && PeoChanged() && !strcmp(Line(LP_PLAYER, RowOf(LP_PLAYER, 24)), "Skip Scenes also skips movies and endings."), "Skip Scenes On: held, yellow, Skip Movies usable");
    CHECK(!strcmp(Value(LP_PLAYER, RowOf(LP_PLAYER, 23)), "On"), "its word");
    Press(LP_PLAYER, 23, 0);
    CHECK(!PeoChanged() && !g_dy[23].yellow && g_dy[24].grey, "stepped back: no question, not yellow, grey again");
    // v3.108.0 COMPANION: grey while Henry is played; with Eileen a step is held like the others and says when it comes
    CHECK(g_dy[22].grey && !strcmp(Value(LP_PLAYER, 6), "Eileen") && !strcmp(Line(LP_PLAYER, 6), "Only while you play Eileen"), "Companion: %s, %s", Value(LP_PLAYER, 6), Line(LP_PLAYER, 6));
    i = g_psSets, Press(LP_PLAYER, 22, 1), CHECK(g_greyBuzz == 2 && g_psSets == i, "grey: nothing is set");
    Press(LP_PLAYER, 21, 1), CHECK(!g_dy[22].grey && !strcmp(Line(LP_PLAYER, 6), "Who walks with you when you play Eileen."), "usable with Eileen: %s", Line(LP_PLAYER, 6));
    Press(LP_PLAYER, 22, 1), CHECK(g_psV[12] == 1.0f && g_psIni[12] == 0.0f && g_dy[22].yellow && !strcmp(Value(LP_PLAYER, 6), "Henry") && !strcmp(Line(LP_PLAYER, 6), "Henry comes with you from the next door on."), "Henry: %s, %s", Value(LP_PLAYER, 6), Line(LP_PLAYER, 6));
    PeoLeave(0, "t"), CHECK(g_psV[12] == 0.0f && g_psV[0] == 0.0f && !PeoChanged() && !strcmp(Value(LP_PLAYER, 6), "Eileen"), "No: Eileen again");
    memset(g_psSettled, 0, sizeof g_psSettled);
    // the note
    g_psNote = 1, Press(LP_PLAYER, 21, 1);
    CHECK(!strcmp(Value(LP_PLAYER, 5), "Eileen") && !strcmp(Line(LP_PLAYER, 5), "Waits for a safe moment"), "Play As waits: %s", Line(LP_PLAYER, 5));
    g_psWhy = 1, PeoFrame(LP_PLAYER);
    CHECK(g_dy[21].grey && !strcmp(Line(LP_PLAYER, 5), "Locked in the last fight"), "a reason that comes by itself shows in the next frame");
    g_psWhy = g_psNote = 0;
    // refused though not grey
    PeoFrame(LP_PLAYER), g_psRefuse = 1, i = (int)g_psV[0], Press(LP_PLAYER, 21, 1);
    CHECK(g_buzz == 1 && (int)g_psV[0] == i && !strcmp(Value(LP_PLAYER, 5), i ? "Eileen" : "Henry"), "refused: her value stays on the row");
    g_psRefuse = 0;
    // the folder
    CHECK(Press(LP_PLAYER, PEO_FOLDER, 1) == 4 && g_subReq == (REQ_OPEN | LP_PEILEEN), "the folder row asks for page 41");
    CHECK(SubScreen(g_menu + 0xB0) == 1 && g_lpage == LP_PEILEEN && g_loadedSlot == 2 && *(int *)(g_menu + 0xFC) == 2, "page 41 in slot 2");
    PeoFrame(LP_PEILEEN);
    for (i = 0; i < 8; ++i) CHECK(!strcmp(Label(LP_PEILEEN, i), kF[i]) && !strcmp(Value(LP_PEILEEN, i), kV[i]), "page 41 row %d: %s = %s", i, Label(LP_PEILEEN, i), Value(LP_PEILEEN, i));
    CHECK(!strcmp(Txt(g_lpTitle[LP_PEILEEN]), "Eileen"), "its title");
    for (i = 0; i < 5; ++i) { static const char *const w[] = { "After Hits", "In Dodges", "Off", "Both", "After Hits" }; Press(LP_PEILEEN, 29, 1); CHECK(!strcmp(Value(LP_PEILEEN, 3), w[i]), "Grace Period step %d: %s", i, Value(LP_PEILEEN, 3)); }
    // Custom
    g_psV[4] = -1.0f, PeoFrame(LP_PEILEEN);
    CHECK(!strcmp(Value(LP_PEILEEN, 3), "Custom"), "Custom: %s", Value(LP_PEILEEN, 3));
    Press(LP_PEILEEN, 29, 1);
    CHECK(!strcmp(Value(LP_PEILEEN, 3), "Both"), "right of Custom: %s", Value(LP_PEILEEN, 3));
    g_psV[4] = -1.0f, PeoFrame(LP_PEILEEN), Press(LP_PEILEEN, 29, 0);
    CHECK(!strcmp(Value(LP_PEILEEN, 3), "Off"), "left of Custom: %s", Value(LP_PEILEEN, 3));
    Go(REQ_BACK);
    CHECK(g_lpage == LP_PLAYER && g_lcursor[LP_PLAYER] == 0, "Back lands on the folder row (%d)", g_lcursor[LP_PLAYER]);
    // Custom at the opening: No gives it back, never as a number
    Back0(), g_psV[4] = g_psIni[4] = -1.0f, Player(), Go(REQ_OPEN | LP_PEILEEN), PeoFrame(LP_PEILEEN);
    r = RowOf(LP_PEILEEN, 29);
    CHECK(!g_dy[29].yellow && g_lpTable[LP_PEILEEN][7 * r + 4] == 5, "Custom as it was: not yellow, five values measured");
    Press(LP_PEILEEN, 29, 1), CHECK(g_dy[29].yellow && PeoChanged(), "changed");
    i = g_psSets, PeoLeave(0, "t"), CHECK(g_psV[4] == -1.0f && g_psSets == i && !strcmp(Value(LP_PEILEEN, r), "Custom") && !PeoChanged(), "No: Custom again, nothing set value by value");
    // the pack page's refill must not take her rows' slots; one row less; no fade route
    Back0(), Open(), OlDyRefill(LP_YCONTENT), CHECK(g_dy[21].shown && g_dy[22].shown && g_dy[34].shown, "Custom Content's refill leaves her slots");
    g_psShown = 0xFFF, Player(), CHECK(g_lpCount[LP_PLAYER] == 10 && RowOf(LP_PLAYER, 22) < 0 && RowOf(LP_PLAYER, 21) == 5 && RowOf(LP_PLAYER, PEO_FOLDER) == 0, "v3.108.0: an older version of hers has no row Companion");
    g_psShown = 0x1FFF & ~(1 << 8), Player(), CHECK(g_lpCount[LP_PLAYER] == 10 && RowOf(LP_PLAYER, 23) < 0, "a row of ours is left out");
    g_psShown = 1, Player(), CHECK(g_lpCount[LP_PLAYER] == 6 && RowOf(LP_PLAYER, PEO_FOLDER) < 0 && g_lpCount[LP_PEILEEN] == 0, "no row for the folder: no folder");
    Back0(), g_subScreenOn = 0, Open(), CHECK(RowOf(LP_PLAYER, PEO_FOLDER) < 0, "no fade route: no folder"), g_subScreenOn = 1, Fresh();
    // every text fits
    Back0(), Player();
    for (i = 0; i < PS_N; ++i) { int w; CHECK(strlen(kPsRow[i].label) <= 18 && strlen(kPsRow[i].help) <= 52, "%s: too long", kPsRow[i].label); for (w = 0; w < kPsRow[i].nwords; ++w) CHECK(strlen(kPsRow[i].words[w]) <= 13, "word"); }
    CHECK(g_peoWordN < 2 * PEO_WSN, "%d words", g_peoWordN);
}
// v3.117.0 REGEN: our row Eileen's Regen on page 41: only beside a table of hers without the row 502
static int RegenRow(int lp) { int r, at = -1, n = 0; for (r = 0; r < g_lpCount[lp]; ++r) if (g_olKind[lp][r] == OLK_VALUE && g_olSrc[lp][r] == OLS_HERREGEN) at = r, ++n; return n > 1 ? -2 : at; }
static int RegenRows(void) { int lp, n = 0; for (lp = 0; lp < LP_MAX; ++lp) n += RegenRow(lp) != -1; return n; }
static void TestRegen(void)
{
    static const char *const kF[] = { "Outfit", "Blood", "Condition", "Grace Period", "", "Eileen", "Eileen In Scenes", "Eileen In Endings", "Fits" };
    int i;
    Back0(), g_psGone = 0, Fresh(), Player();  // v1.59.0
    CHECK(g_lpCount[LP_PEILEEN] == 9 && !RegenRows(), "beside her row 502: 9 rows, none of ours (%d)", g_lpCount[LP_PEILEEN]);
    g_psGone = 1, Fresh(), Open(), Same("with our row, the other pages", 1), Player();
    CHECK(g_lpCount[LP_PEILEEN] == 10 && RegenRow(LP_PEILEEN) == 4 && RegenRows() == 1 && g_lpCount[LP_PLAYER] == 11, "without 502: our row once, right after Grace Period (%d rows, row %d)", g_lpCount[LP_PEILEEN], RegenRow(LP_PEILEEN));
    for (i = 0; i < 9; ++i) if (i != 4) CHECK(!strcmp(Label(LP_PEILEEN, i), kF[i]), "page 41 row %d: %s", i, Label(LP_PEILEEN, i));
    CHECK(g_olKind[LP_PEILEEN][9] == OLK_BACK && g_lpTable[LP_PEILEEN][7 * 4] == 0x10000 + OLS_HERREGEN, "Back last; the row's own record");
    Go(REQ_OPEN | LP_PEILEEN), PeoFrame(LP_PEILEEN), Press(LP_PEILEEN, 30, 1), CHECK(!strcmp(Value(LP_PEILEEN, 5), "At Your Side"), "the rows under it keep their inputs: %s", Value(LP_PEILEEN, 5));
    PeoLeave(0, "t"), Go(REQ_BACK), Back0();
    g_psShown = 1, Player(), CHECK(g_lpCount[LP_PEILEEN] == 2 && RegenRow(LP_PEILEEN) == 0 && RowOf(LP_PLAYER, PEO_FOLDER) == 0, "alone on the page: the folder stands (%d)", g_lpCount[LP_PEILEEN]);
    Back0(), g_subScreenOn = 0, Open(), CHECK(RowOf(LP_PLAYER, PEO_FOLDER) < 0, "no fade route: no folder"), g_subScreenOn = 1;
    Fresh(), Player(), Go(REQ_OPEN | LP_PEILEEN), g_psOn = 0, PeoFrame(LP_PEILEEN), PeoFrameEnd();
    CHECK(g_lpage == LP_PLAYER && RowOf(LP_PLAYER, PEO_FOLDER) < 0, "she goes away on her page: the Player page, no folder to ours either");
    Fresh(), Open(), CHECK(!RegenRows() && g_lpCount[LP_PEILEEN] == 0, "without her: no page"), Same("without her, her table read once", 0);
    g_psGone = 0, Back0(), Fresh();
}
static void Change(void) { g_log[0] = 0, Back0(), Player(), Press(LP_PLAYER, 23, 1); CHECK(PeoChanged() && g_peoPend, "a change is held"); }
static void Frames(int n) { while (n--) PeoFrame(g_lpage), PeoFrameEnd(); }
static void Closing(int discard) { *(int *)(g_menu + 0x108) = 1, *(int *)(g_menu + 0x114) = discard; for (g_fade = 0; g_fade < 0x78; g_fade += 8) PeoFrameEnd(); }
static void TestWays(void)
{
    char *c, *p, *q;
    Change(), Frames(5), Settled(0, 0, "Options open");
    PeoLeave(1, "Yes"), Closing(0), g_fade = 0x80, PeoFrameEnd(), PeoFrameEnd();
    Settled(0, 1, "Yes"), CHECK(g_psIni[8] == 1.0f, "Yes: in her ini");
    Change(), Closing(1), Settled(0, 0, "No, before the black frame"), g_fade = 0x80, PeoLeave(0, "No"), PeoFrameEnd();
    Settled(1, 0, "No"), CHECK(g_psV[8] == 0.0f, "No: the old value");
    Change(), Closing(1), g_fade = 0x80, PeoFrameEnd(), Settled(1, 0, "No, should DiscardOwn not get there");
    Change(), Press(LP_PLAYER, 23, 0), CHECK(!PeoChanged(), "no question"), Closing(0), Settled(0, 0, "in the fade"), g_fade = 0x80, PeoFrameEnd(), PeoFrameEnd(), Settled(0, 1, "no question");
    Change(), *(int *)(g_menu + 0x108) = 1, Frames(9), Settled(0, 0, "Esc at the question: Options stays, the change is still held");
    CHECK(PeoChanged(), "and still asks");
    *(int *)(g_menu + 0x108) = 4, g_fade = 0x80, PeoFrameEnd(), Settled(0, 0, "the black frame of a folder is no way out");
    PeoLeave(1, "WM_CLOSE"), Settled(0, 1, "the window closed");
    Change(), Open(), Settled(0, 1, "left behind: the next opening"), CHECK(!PeoChanged() && g_peoSnap[2] == 1.0f, "and what she has is the old value now");
    Change(), g_psFail = 1, PeoLeave(1, "Yes"), Settled(0, 1, "not saved"), CHECK(!strcmp(Value(LP_PLAYER, RowOf(LP_PLAYER, 23)), "Off") && strstr(g_log, "not all of it is saved"), "not saved: the row shows what she has");
    Back0(), Player(), PeoLeave(1, "x"), PeoLeave(0, "x"), g_fade = 0x80, *(int *)(g_menu + 0x108) = 1, PeoFrameEnd(), Settled(0, 0, "nothing touched, nothing settled");
    // she goes away
    Change(), g_psOn = 0, PeoFrame(LP_PLAYER), CHECK(!PeoChanged(), "gone: nothing to ask"), g_loaded = -1, *(int *)(g_menu + 0x38 + 0x30) = 6, *(int *)(g_menu + 0xFC) = 1, PeoFrameEnd();
    Settled(1, 0, "gone"), CHECK(g_loaded == LP_PLAYER && g_lpCount[LP_PLAYER] == 5 && g_lcursor[LP_PLAYER] == 4 && g_cursorNext == 4, "gone on the Player page: five rows, the cursor on Back (%d rows, cursor %d)", g_lpCount[LP_PLAYER], g_lcursor[LP_PLAYER]);
    g_loaded = -1, Frames(3), CHECK(g_loaded == -1, "loaded once");
    Dump(), Same("gone while open, all pages but the cursors", 1);
    Back0(), Player(), Go(REQ_OPEN | LP_PEILEEN), g_psOn = 0, PeoFrame(LP_PEILEEN), PeoFrameEnd();
    CHECK(g_lpage == LP_PLAYER && g_lpCount[LP_PLAYER] == 5 && g_slotPage[1] == LP_PLAYER && *(int *)(g_menu + 0xFC) == 1 && g_lcursor[LP_PLAYER] == 0 && g_cursorNext == 0, "gone on her page: the Player page, first row");
    Back0(), Player(), Press(LP_PLAYER, PEO_FOLDER, 1), g_psOn = 0, PeoFrame(LP_PLAYER), PeoFrameEnd(), CHECK(g_subReq != 0, "gone in the fade to her page: the fade goes on"), SubScreen(g_menu + 0xB0);
    CHECK(g_lpage == LP_PLAYER && g_lpCount[LP_PLAYER] == 5, "and ends on the Player page");
    Back0(), Player(), g_psOn = 0, g_pending = 0, g_loaded = -1, PeoFrame(LP_PLAYER), PeoFrameEnd(), CHECK(g_loaded == -1, "never while a page slides"), g_pending = -1;
    Back0(), g_psOn = 0, Open(), Go(REQ_JUMP | LP_GAMEPLAY), g_psOn = 1, Go(REQ_OPEN | LP_PLAYER), PeoFrame(LP_PLAYER), CHECK(g_lpCount[LP_PLAYER] == 11 && !PeoChanged(), "she comes while Options is open: rows at the next load, not yellow");
    g_psOn = 1, Fresh(), Back0(), Player(), g_psOn = 0, PeoFrame(LP_PLAYER), *(int *)(g_menu + 0x38 + 0x30) = 2, *(int *)(g_menu + 0xFC) = 1, PeoFrameEnd();
    CHECK(g_lcursor[LP_PLAYER] == 1, "v3.109.0 OPT: gone with the cursor on Regeneration: it stays there, one row up (%d)", g_lcursor[LP_PLAYER]);
    g_psOn = 1;
    // the calls in the dll's own code, each in its place
    c = ReadAll(PEO_SRC_DIR "/sh4windowmod.c");
#define INFN(fn, what, msg) p = strstr(c, fn), CHECK(p != NULL, "%s", fn), q = p ? strstr(p, "\n}") : NULL, p = p ? strstr(p, what) : NULL, CHECK(p && q && p < q, msg)
    INFN("\nstatic void __cdecl SetResIndex(int idx)\n", "\n    if (!g_inDiscard) PeoLeave(1, ", "SetResIndex: Yes settles, a discard does not");
    INFN("\nstatic void __cdecl DiscardOwn(void)\n", "\n        PeoLeave(0, ", "DiscardOwn: No");
    INFN("\nstatic void __cdecl ResetPages(void)\n", "\n    PeoOpen();", "ResetPages: PeoOpen");
    INFN("\nstatic void __cdecl FrameEndC(void)\n", "\n    PeoFrameEnd();", "FrameEndC: PeoFrameEnd");
    p = strstr(c, "\n    case WM_CLOSE:"), q = p ? strstr(p, "break;") : NULL, p = p ? strstr(p, "PeoLeave(1, ") : NULL, CHECK(p && q && p < q, "WM_CLOSE");
    p = strstr(c, "\n    case WM_ENDSESSION:"), q = p ? strstr(p, "break;") : NULL, p = p ? strstr(p, "PeoLeave(1, ") : NULL, CHECK(p && q && p < q, "WM_ENDSESSION");
    CHECK(strstr(c, "|| PeoChanged()") != NULL, "PadChanged asks for hers");
    c = ReadAll(PEO_SRC_DIR "/look.inc"), CHECK(strstr(c, "\n            PeoFrame(g_slotPage[slot]);") != NULL, "look.inc: PeoFrame");
    c = ReadAll(PEO_SRC_DIR "/packrows.inc"), CHECK(strstr(c, "\n    DyHideSlots(1, PEO_S0 - 1);") != NULL, "packrows.inc hides its own slots only");
    c = ReadAll(PEO_SRC_DIR "/sh4windowmod.c"), CHECK(strstr(c, "\n    if (!(req & REQ_JUMP)) g_lcursor[lp] = 0;") != NULL && strstr(c, "\n    if (lp == LP_YCONTENT) OlDyRefill(lp);") != NULL, "v3.115.0 X1: Custom Content opens on its first row (Packs), made from the packs there are now");
}
int main(int argc, char **argv)
{
    if (argc > 2 && !strcmp(argv[1], "--pages")) { FILE *f; int i; Fresh(), Player(), Dump(); f = fopen(argv[2], "wb"); for (i = 0; i < 2; ++i) g_dumpN = 0, DumpPage(i ? 41 : 10), fwrite(g_dump, 1, g_dumpN, f); fclose(f); return 0; }
    g_gold = ReadAll(argc > 1 ? argv[1] : "data\\peo_pages_v3960.txt");
    TestWithout(), TestWith(), TestRegen(), TestWays();
    printf("peopt_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
#endif
