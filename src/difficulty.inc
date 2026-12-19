// difficulty.inc - v3.81 R2: Gameplay > Combat > Difficulty (OLS_DIFF), the running game's level changed live (the row of L0).
// The level: int gGame.difficulty at 0xFD5A84 (1 Easy, 2 Normal, 3 Hard; SH4Decomp room.c DifficultySet 0x4F7620 /
// DifficultyGet 0x4F7640). Left / Right pick a level (nothing written), Enter writes it (only 1..3, inside __try; a fault
// turns the row off for the session, logged once). Grey outside a game ("Only in a game: start or load one.").
// Not stored: no ini key (the level lives in the save: SaveBuild copies it to the slot at the next save, a load sets it back).
// What reads it when (NOTES_R2.md): every frame / every use = at once (player damage taken via defense, healing amounts,
// pickups and examine points of the level, ammo per pickup, enemy attack power, enemy AI timers); at an enemy's creation =
// its health (from the next room / respawn); the ending's rank reads it at the ending. The pure logic: difficulty_sim.h.
// Built by layout.inc OlSrcNew; look.inc LkRowGrey asks DifLkGrey; layout.inc OlSrcChanged asks DifRowChanged.
// Text ids: MSG_V65 + 156 .. 162 (IDS_381.md: R2's 156 .. 170), routed by sh4windowmod.c MsgText to DifText.
#include "difficulty_sim.h"
#define DIF_N 3
#define DIF_V65_0 156
enum { DIFT_PRESS0, DIFT_PRESS1, DIFT_PRESS2, DIFT_GREY, DIFT_FAULT, DIFT_ODD, DIFT_NOW, DIFT_N };  // MSG_V65 + 156 .. 162
typedef char DifIdsFit[DIF_V65_0 + DIFT_N - 1 <= 170 ? 1 : -1];  // R2's range ends at 170
static const char *const kDifLine[DIFT_N] = {
    "Press Enter to set Easy (the save keeps it).",
    "Press Enter to set Normal (the save keeps it).",
    "Press Enter to set Hard (the save keeps it).",
    "Only in a game: start or load one.",
    "Not available: see SH4Refined.log.",
    "The game's level is not Easy, Normal or Hard.",
    "Damage and items now; enemy HP next room.",
};  // (font 1 widths, tools\desc_measure.py: 297 .. 401 px of 416)
static const char *const kDifName[DIF_N] = { "Easy", "Normal", "Hard" };
static BYTE g_txtDif[DIFT_N][64];
static int g_difTxtMade;
static DWORD g_difIds[DIF_N], g_difRowD;
static int g_difIdsMade;
static DifState g_dif = { -1, -1, 0, 0 };
static volatile LONG g_difQ;

static void DifTexts(void)
{
    int i;
    if (g_difTxtMade) return;
    for (i = 0; i < DIFT_N; ++i) Encode(g_txtDif[i], sizeof g_txtDif[0], kDifLine[i]);
    g_difTxtMade = 1;
}
static const BYTE *DifText(int id)  // sh4windowmod.c MsgText: MSG_V65 + 156 .. 162
{
    const int k = id - (MSG_V65 + DIF_V65_0);
    DifTexts();
    return g_txtDif[k >= 0 && k < DIFT_N ? k : DIFT_FAULT];
}
static int DifInGame(void) { return RzInGame(); }  // engine top mode 6 (randomizer.inc: the one "in a game" rule)
// the game's level (raw, any int), or 0 after a fault (then the row is off for the session)
static int DifRead(void)
{
    int v = 0;
    if (g_dif.faulted) return 0;
    __try {
        v = *(volatile const int *)0xFD5A84;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_dif.faulted = 1;
        if (LogQuota(&g_difQ, 1)) Log("difficulty: reading the game's level (0xFD5A84) faulted: the Difficulty row is off for this session");
        v = 0;
    }
    return v;
}
static void DifWrite(int was, int v)  // v: 1..3 only (DifInput's DIFA_APPLY), the game thread (the Options input)
{
    int now = 0;
    if (v < 1 || v > 3 || g_dif.faulted) return;
    __try {
        *(volatile int *)0xFD5A84 = v;
        now = *(volatile const int *)0xFD5A84;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_dif.faulted = 1;
        if (LogQuota(&g_difQ, 1)) Log("difficulty: writing the game's level (0xFD5A84) faulted: the Difficulty row is off for this session");
        return;
    }
    Log("difficulty: %s -> %s (Options; damage, healing and items at once, enemy health from the next room, saved at the next save)%s",
        DifIdxOfGame(was) >= 0 ? kDifName[was - 1] : "?", kDifName[v - 1], now == v ? "" : " - read back differs");
}
static int DifValue(void) { return DifShown(&g_dif, DifInGame(), DifRead(), GetTickCount()); }
static int DifRowChanged(void) { return 0; }  // not stored and applied on Enter: never yellow, never in the exit's "No"
// look.inc LkRowGrey: the Difficulty row on the page shown, grey outside a game / faulted / an odd value
static int __cdecl DifIn(BYTE *c, int k);
static int DifLkGrey(int page, int row)
{
    const DWORD *t;
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    t = g_lpTable[page] + 7 * row;
    if (t[0] != (DWORD)(ULONG_PTR)DifIn) return 0;
    return DifGrey(&g_dif, DifInGame(), DifRead());
}
static int __cdecl DifIn(BYTE *c, int k)  // Left / Right / arrow clicks pick, Enter applies (CamDir's tests: an arrow wins)
{
    const int pad = ((Fn1)0x5542C0)(0), conf = ((Fn2)0x4F84A0)(0, 0x11);
    const int lc = *(int *)0x1092214 && ((Fn0)0x405490)(), rc = *(int *)0x1092218 && ((Fn0)0x405490)();
    const int raw = DifRead();
    int w, a;
    (void)c; (void)k;
    a = DifInput(&g_dif, DifInGame(), raw, GetTickCount(), (pad & 4) || lc, (pad & 8) || rc, conf && !lc && !rc && !(pad & 0x0C), &w);
    if (a == DIFA_BUZZ) return GreyRowBuzz();
    if (a == DIFA_PICK || a == DIFA_APPLY) ((Fn1)0x56CC40)(0x9C43);  // the stock "value changed" sound
    if (a == DIFA_APPLY) DifWrite(raw, w);
    return 0;
}
static int __cdecl DifGet(void) { return DifValue(); }
static int __cdecl DifDesc(void)
{
    int idx;
    const int l = DifLine(&g_dif, DifInGame(), DifRead(), GetTickCount(), &idx);
    switch (l) {
    case DIFL_GREY: return MSG_V65 + DIF_V65_0 + DIFT_GREY;
    case DIFL_FAULT: return MSG_V65 + DIF_V65_0 + DIFT_FAULT;
    case DIFL_ODD: return MSG_V65 + DIF_V65_0 + DIFT_ODD;
    case DIFL_PRESS: return MSG_V65 + DIF_V65_0 + DIFT_PRESS0 + (idx >= 0 && idx < DIF_N ? idx : 1);
    default: return MSG_V65 + DIF_V65_0 + DIFT_NOW;
    }
}
// layout.inc OlSrcNew: the row into the page's record r7, label = its text id
static void DifFillRow(DWORD *r7, int label)
{
    if (!g_difIdsMade) {
        g_difIds[0] = (DWORD)Ol4Add(OLW_COMBAT_DIFFICULTY_V_EASY);
        g_difIds[1] = (DWORD)Ol4Add(OLW_COMBAT_DIFFICULTY_V_NORMAL);
        g_difIds[2] = (DWORD)Ol4Add(OLW_COMBAT_DIFFICULTY_V_HARD);
        g_difRowD = (DWORD)Ol4Add(OLW_COMBAT_DIFFICULTY_D);  // (kept pooled: the layout counts its texts; DifDesc answers its own lines)
        g_difIdsMade = 1;
    }
    DifTexts();
    FillRow(r7, DifIn, DifGet, g_difIds, DIF_N, label, DifDesc);
}
