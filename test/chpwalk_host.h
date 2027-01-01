// v3.106.0 CHP: what test\chpwalk_test.c gives src\wtstore.inc and src\chances.inc in place of the dll's own files
#define V373_HAVE_PRESETS 0
#include "../src/weights_sim.h"
#include "../src/layout_sim.h"
#include "../src/ol_words.h"
typedef BYTE Text8;
static int g_iniFallback, g_snapOn = 1, g_olOn = 1, g_lpage = -1, g_lpCount[LP_MAX];
static char g_iniPath[MAX_PATH] = "memory";
static CRITICAL_SECTION g_cs;
static void GpLock(void) { EnterCriticalSection(&g_cs); }
static void GpUnlock(void) { LeaveCriticalSection(&g_cs); }
static void Log(const char *f, ...) { (void)f; }
static void LogV(const char *f, ...) { (void)f; }
static void LogAnomaly(const char *w, const char *f, ...) { printf("ANOMALY %s: %s\n", w, f); }
static int LogQuota(volatile LONG *q, int n) { (void)q, (void)n; return 0; }
static int g_clicks, g_buzz, g_press, g_held, g_enter, g_cursorArg = -1, g_graphOn;
#define CN_BUZZ() (++g_buzz)
#define CN_CLICK() (++g_clicks)
static WtMask g_maskI, g_maskE, g_maskS;
#define WTP_LEGACY 0x01u
#define WTP_REROLLED 0x02u
#define WTP_EMPTY 0x04u
#define WTP_TILT 0x08u
typedef void(__cdecl *Fn1)(int);
enum { RZI_OFF, RZI_WORLD, RZI_ALL };
enum { RMM_OFF, RMM_WORLD, RMM_ALL };
enum { GP_DROP, GP_HOST_N };
static int g_gp[GP_HOST_N], g_rzItems = RZI_ALL, g_rzMon = RMM_ALL, g_rzSeed = 1;
static unsigned g_rzSpread = 1;
#define DROP_LEVELS 5
#define DROP_NORMAL 3
static const struct { float mult; } kDropRates[DROP_LEVELS] = { { 0.0f }, { 0.25f }, { 0.5f }, { 1.0f }, { 2.0f } };  // drops.inc
static void HostWhy(WtMask E, int n, unsigned char *why) { int i; for (i = 0; i < n; ++i) why[i] = E >> i & 1u ? WTW_NONE : WTW_OWNED; }
static void RzMenuItemMask(WtMask *E, unsigned char *why) { *E = g_maskI, HostWhy(*E, WT_N_ITEMS, why); }
static void RmMenuEnemyMask(WtMask *E, unsigned char *why) { *E = g_maskE, HostWhy(*E, WT_N_ENEMIES, why); }
static void DropMenuMask(WtMask *E, unsigned char *why) { *E = g_maskS, HostWhy(*E, WT_N_SUPPLY, why); }
static int RzhDropsNow(void) { return (g_maskS & WT_HERS_MASK) != 0; }
static int RzRerollNow(void) { return 2; }
static int RzRerollOn(int r) { (void)r; return 0; }
static int RzItemsMode(void) { return RZI_ALL; }
static int RzWeaponsOut(void) { return 0; }
static int RzIntOfText(const char *b, int lo, int hi, int def, int *bad) { (void)b, (void)lo, (void)hi; *bad = 0; return def; }
#define MSG_V65 0x5000
#define MSG_V73 0x7300
static const BYTE g_hostBlank[4] = { 0x00, 0x80, 0xFF, 0xFF };
#define V365_BLANK_ID 0x5300
#define V365_BLANK_TEXT g_hostBlank
static const char *const kWtWhyWords[WTW_N] = { "", "Needs Items on.", "Needs Enemies on.", "Needs Supply Drops on.", "Already yours." };
static void Encode(BYTE *o, size_t n, const char *t) { o[0] = 0x00, o[1] = 0x80, strncpy((char *)o + 2, t, n - 3), o[n - 1] = 0; }  // (the text as it is, behind the game's two bytes)
static char g_hostGrey[96];
static int LkGrey65(const char *why, DWORD own, int fallback) { (void)own, (void)fallback; strncpy(g_hostGrey, why, 95); return 0x6500; }
static int Ol4Add(const char *s) { (void)s; return 0x6600; }
static void FillRow(DWORD *r, const void *in, const void *get, const DWORD *ids, int n, int label, const void *ds) { (void)r, (void)in, (void)get, (void)ids, (void)n, (void)label, (void)ds; }
static void VbxForget(int lp) { (void)lp; }
static int g_hostRow;
static int ActiveCursor(void) { return g_hostRow; }
static int OlRowAt(int lp, int row, int *op, int *orow, int *arg) { *op = lp, *orow = row, *arg = g_cursorArg; return OLK_CHANCE; }
static unsigned WtNowMs(void) { return GetTickCount(); }
static int WtPressDir(int *byMouse) { *byMouse = 0; return g_press; }
static int WtHeldDir(void) { return g_held; }
static int FcClickOk(void) { return g_enter; }
static int FcComboOk(void) { return 0; }
static int DifInGame(void) { return 0; }
static int DifRead(void) { return 0; }
static char g_dllDir[MAX_PATH] = ".";
#include "../src/graph_sim.h"
static void GraphSet(const GrIn *in, int lp) { (void)in, (void)lp; g_graphOn = 1; }
static void GraphOff(void) { g_graphOn = 0; }
#include "../src/chances_presets.h"
