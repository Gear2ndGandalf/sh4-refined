// menucheat_b.inc: v3.91 CHB: more of the floating menu's cheats: data, saves and drawing. Included after menucheat.inc (its
// McSaveCopyOnce, McPatch helpers, reasons and McPlay / McInGame). Everything runs on the game thread.
// * Off = the game's own bytes. Bytes are compared before every write; a cheat's sites are written all or none; other
//   bytes there = the row is grey. A fault turns this whole unit off and puts the stock bytes back.
// * The save folder: the only new writer here is McbCopySave, a NEW file (CREATE_NEW, then a rename that never replaces),
//   at most MCB_COPIES_MAX of them; nothing is ever deleted or overwritten. Unlock Extras and Choose Ending copy first.
#include "menucheat_b_sim.h"
#include "sndrand_sim.h"  // v3.106.0 SFX: Random Sounds

typedef struct { const char *key; int lo, hi, def; } McbSpec;  // ini section [Menu], cheats as the others (Keep Cheats)
static const McbSpec kMcbSpec[MCB_N] = { { "SafeRoom302", 0, 1, 0 }, { "DrinksPerFind", 1, 99, 1 }, { "AmpoulesPerFind", 1, 99, 1 },
    { "HideHud", 0, 1, 0 }, { "RandomMusic", 0, 1, 0 }, { "ChooseEnding", 0, MCBE_N - 1, 0 }, { "RandomSounds", 0, SNR_N - 1, 0 },
    { "MedKitsPerFind", 1, 99, 1 } };  // v3.119.0
static int g_mcbV[MCB_N] = { 0, 1, 1, 0, 0, 0, 0, 1 };
static unsigned char g_mcbPend[MCB_N];  // read from the ini, not applied yet (the first play tick does)
static int g_mcbFault, g_mcbAnyPend, g_mcbHold;
static LONG g_mcbLog, g_mcbWhyLog;
static const char kMcbGuards[] = "Stack guards are not in";
#define MCB_MUSIC_AT 0x69CC28u  // seven rows of 48h: world, stream 43000 + row, ...
static unsigned long g_mcbDeal[MCB_MUSIC_N];
static int g_mcbDealt;
static int g_mcbMusicAsk;        // v3.106.0 SFX: the music of this world is to change (the next play tick does it)
static unsigned g_mcbMusicSeed;  // the seed of the deal in the table
static McPatch g_mcbLoadCall[1] = { { 0x41234A, 5, { 0xE8, 0x81, 0xF1, 0xFF, 0xFF }, { 0 } } };  // SoundSetStage's call of 0x4114D0
// the game's table of what one find gives (0x5BF158: four levels of difficulty an item, 0x4F5530 reads it). v3.119.0: the Portable Medical Kit (0x0B) has its
// row there too, but 0x4F5530 stops at the item before it (cmp ecx, 0Bh; jge = "one"): that number goes to 0Ch with the row, and back with it
static McPatch g_mcbDrinks[1] = { { 0x5BF17C, 4, { 1, 1, 1, 1 }, { 1, 1, 1, 1 } } }, g_mcbAmpoules[1] = { { 0x5BF180, 4, { 1, 1, 1, 1 }, { 1, 1, 1, 1 } } },
               g_mcbMedKits[2] = { { 0x5BF184, 4, { 1, 1, 1, 1 }, { 1, 1, 1, 1 } }, { 0x4F5551, 3, { 0x83, 0xF9, 0x0B }, { 0x83, 0xF9, 0x0C } } };
static const struct { McPatch *p; int n; const char *name; } kMcbFind[MCB_FINDS] = { { g_mcbDrinks, 1, "Drinks per Find" },
    { g_mcbAmpoules, 1, "Ampoules per Find" }, { g_mcbMedKits, 2, "Med Kits per Find" } };
static McPatch g_mcbAsk[2] = { { 0x44C6A0, 5, { 0xE8, 0xCB, 0x14, 0x00, 0x00 }, { 0 } }, { 0x547380, 5, { 0xE8, 0x7B, 0xFF, 0xFF, 0xFF }, { 0 } } };

static int McbWr(unsigned long va, const unsigned char *b, int n)  // Poke once per site (it lists it for other tools), then quietly
{
    static unsigned long s_listed[24];
    static int s_n;
    int i;
    for (i = 0; i < s_n && s_listed[i] != va; ++i) {}
    if (i == s_n) {
        if (!Poke(va, b, n)) return 0;
        if (s_n < 24) s_listed[s_n++] = va;
    } else {
        RateWrite(va, b, n);
    }
    return !memcmp((const void *)(ULONG_PTR)va, b, (size_t)n);
}
// n sites to newOn[] (NULL = stock): all or none. 0 = other bytes there or a write failed (nothing of ours was changed by it)
static int McbBytes(McPatch *p, int n, const unsigned char (*newOn)[8], const char *what)
{
    int i, ok = McPatchState(p, n, McRd) != MCP_FOREIGN && McPatchSwitch(p, n, 0, McRd, McbWr);
    if (ok && newOn) {
        for (i = 0; i < n; ++i) memcpy(p[i].on, newOn[i], (size_t)p[i].len);
        ok = McPatchSwitch(p, n, 1, McRd, McbWr);
    }
    if (!ok && LogQuota(&g_mcbLog, 20)) Log("menu: %s: %08lX holds other bytes (another mod?) or cannot be written: left as it is", what, p[0].va);
    return ok;
}
// Random Music: 0 = stock, 1 = our deal, 2 = not the game's table. v3.106.0 SFX: whole rows (world, piece, the layers' groups)
static void McbMusicRowOf(int k, int world, int *out18)
{
    out18[0] = world, out18[1] = 43000 + k;
    McbMusicGroups(k, world, out18 + 2);
}
static int McbMusicState(void)
{
    int b[18], want[18];
    int k, stock = 0, ours = 0;
    for (k = 0; k < MCB_MUSIC_N; ++k) {
        if (!McRd(MCB_MUSIC_AT + (unsigned long)k * 0x48, (unsigned char *)b, 0x48)) return 2;
        McbMusicRowOf(k, (int)kMcbWorld[k], want);
        stock += !memcmp(b, want, sizeof b);
        if (!g_mcbDealt) continue;
        McbMusicRowOf(k, (int)g_mcbDeal[k], want);
        ours += !memcmp(b, want, sizeof b);
    }
    return stock == MCB_MUSIC_N ? 0 : ours == MCB_MUSIC_N ? 1 : 2;
}
static int McbMusicWrite(const unsigned long *w)
{
    int row[18], k;
    for (k = 0; k < MCB_MUSIC_N; ++k) {
        McbMusicRowOf(k, (int)w[k], row);
        if (McbWr(MCB_MUSIC_AT + (unsigned long)k * 0x48, (const unsigned char *)row, 0x48)) continue;
        for (; k >= 0; --k) McbMusicRowOf(k, (int)kMcbWorld[k], row), McbWr(MCB_MUSIC_AT + (unsigned long)k * 0x48, (const unsigned char *)row, 0x48);
        return 0;
    }
    return 1;
}
static void McbFaulted(const char *where);
static int McbMusic(int on);
// v3.106.0 SFX: in place of 0x4114D0 in SoundSetStage 0x412340 (game thread, a world's load), only while the row is on: the game picks the music
// file by the world. It is told the world whose own piece ours plays, for the length of the call, and loads that file.
static void __fastcall McbMusicLoad(BYTE *mgr)
{
    int *const stage = (int *)(mgr + 0x7DC510);
    const int world = *stage;
    __try {
        int k;
        if (g_mcbV[MCB_MUSIC] && g_rzSeed && !g_mcbFault && McbMusic(1) && (k = McbMusicRow(g_mcbDeal, world)) >= 0) {
            *stage = (int)kMcbWorld[k];
            LogV("menu: Random Music: world %d plays the piece %d of world %lu (seq%d.pac)", world, 43000 + k, kMcbWorld[k], McbMusicFile(k));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mcbMusicAsk = 0;
    }
    ((void(__fastcall *)(BYTE *))0x4114D0)(mgr);
    *stage = world;
}
static int McbMusic(int on)
{
    unsigned long deal[MCB_MUSIC_N];
    const unsigned seed = (unsigned)g_rzSeed;  // the randomizer's (0 = not read yet)
    const int st = McbMusicState();
    McPatchCall(&g_mcbLoadCall[0], 0xE8, (unsigned long)(ULONG_PTR)McbMusicLoad);
    if (!on) McPatchSwitch(g_mcbLoadCall, 1, 0, McRd, McbWr);  // (first, whatever the table holds)
    if (st == 2 || McPatchState(g_mcbLoadCall, 1, McRd) == MCP_FOREIGN) {
        if (LogQuota(&g_mcbLog, 20)) Log("menu: Random Music: the music table at 0069CC28 or the call at 0041234A is not the game's (another mod?): left as it is");
        return 0;
    }
    if (!on) {
        if (st == 1) g_mcbMusicAsk = 1;
        return st == 0 || McbMusicWrite(kMcbWorld);
    }
    if (st == 1 && seed == g_mcbMusicSeed) return 1;
    McbMusicDeal(seed, deal);
    if (!McPatchSwitch(g_mcbLoadCall, 1, 1, McRd, McbWr) || !McbMusicWrite(deal)) {
        McPatchSwitch(g_mcbLoadCall, 1, 0, McRd, McbWr);
        if (LogQuota(&g_mcbLog, 20)) Log("menu: Random Music: the table could not be written: stays off");
        return 0;
    }
    memcpy(g_mcbDeal, deal, sizeof deal), g_mcbDealt = 1, g_mcbMusicSeed = seed, g_mcbMusicAsk = 1;
    LogV("menu: Random Music: dealt from seed %u (the pieces of worlds 4 6 7 8 3 5 2 go to worlds %lu %lu %lu %lu %lu %lu %lu)", seed, deal[0], deal[1], deal[2],
         deal[3], deal[4], deal[5], deal[6]);
    return 1;
}
// v3.106.0 SFX: a change in the middle of a world: the piece that plays is ended and the right one started, as at the world's load
// (SndStageZoneLoadStep 0x56E1B0, without its reset of the sound level). A place whose music has been ended stays quiet.
static void McbMusicNow(void)
{
    const int *const seq = (const int *)0x13CD830;  // {state, piece, waiting piece, .., .., piece asked for last}
    const int stage = MC_I(0xFD5A90), want = ((int(__cdecl *)(int))0x56C0E0)(stage), file = McbMusicFile(want - 43000);
    if (MC_I(0x13D6664) || MC_I(0x13D6624)) return;  // a world's sounds or a piece are being loaded: next tick
    g_mcbMusicAsk = 0;
    if (want < 43000 || (seq[0] != 1 && seq[0] != 2 && !(seq[0] == 4 && seq[2] != -1)) || (seq[5] == want && MC_I(0xECB174) == file)) return;
    ((void(__cdecl *)(int))0x56BE50)(1);
    ((void(__cdecl *)(int))0x40BF70)(stage);
    ((void(__cdecl *)(int, int, int, float))0x56D5A0)(want, 2, 0, 127.0f);
    LogV("menu: Random Music: world %d plays %d from now on (seq%d.pac)", stage, want, MC_I(0xECB174));
}
static int McbData(int i, int v)  // i: kMcbFindRow's
{
    unsigned char on[2][8] = { { 0 }, { 0x83, 0xF9, 0x0C } };
    memset(on[0], v, 4);
    return McbBytes(kMcbFind[i].p, kMcbFind[i].n, v > 1 ? on : NULL, kMcbFind[i].name);
}
static int McbEnding(int v)
{
    unsigned char on[2][8];
    McbEndingBytes(McbEndingAnswer(v, 0), on[0]), McbEndingBytes(McbEndingAnswer(v, 1), on[1]);
    return McbBytes(g_mcbAsk, 2, v ? on : NULL, "Choose Ending");
}
// the give list gives exactly one: the game's own byte for the length of the call (McRun), and counts 1 for the belt's room
static void McbUnitHold(int hold)
{
    int i;
    g_mcbHold = hold;
    if (g_mcbFault) return;
    for (i = 0; i < MCB_FINDS; ++i)
        if (g_mcbV[kMcbFindRow[i]] > 1) McbData(i, hold ? 1 : g_mcbV[kMcbFindRow[i]]);
}
static int McbGiveUnit(int id, int unit)
{
    int i;
    for (i = 0; i < MCB_FINDS; ++i)
        if (id == kMcbFindItem[i] && g_mcbV[kMcbFindRow[i]] > 1) return 1;
    return unit;
}

#include "sndrand.inc"  // v3.106.0 SFX: Random Sounds

static const char *McbWhy(int id)
{
    if (id < 0 || id >= MCB_N) return kMcHere;
    if (g_mcbFault) return kMcFault;
    switch (id) {
    case MCB_SAFE302: return g_pcOn[PC_PACT] ? NULL : kMcOther;
    case MCB_DRINKS: case MCB_AMPOULES: case MCB_MEDKITS:
        if (!g_invGuardOk) return kMcbGuards;  // a saved stack above 10 needs the thief's guard
        return McPatchState(kMcbFind[McbFindOf(id)].p, kMcbFind[McbFindOf(id)].n, McRd) == MCP_FOREIGN ? kMcOther : NULL;
    case MCB_HIDEHUD: return g_spInstalled ? NULL : kMcOther;
    case MCB_MUSIC: return McbMusicState() == 2 || McPatchState(g_mcbLoadCall, 1, McRd) == MCP_FOREIGN ? kMcOther : NULL;
    case MCB_SOUNDS: return SnrState() == 2 ? kMcOther : NULL;  // v3.106.0 SFX
    case MCB_ENDING: return McPatchState(g_mcbAsk, 2, McRd) == MCP_FOREIGN ? kMcOther : NULL;
    }
    return NULL;
}
static int McbApply(int id, int v)  // 1 = in force
{
    const int on = v != kMcbSpec[id].def;
    if (on && McbWhy(id)) return 0;
    switch (id) {
    case MCB_SAFE302: InterlockedExchange(&g_mcbSafe302, v); return 1;
    case MCB_DRINKS: case MCB_AMPOULES: case MCB_MEDKITS: return McbData(McbFindOf(id), v);
    case MCB_HIDEHUD: InterlockedExchange(&g_mcbHideHud, v); return 1;
    case MCB_MUSIC: return on && !g_rzSeed ? 1 : McbMusic(on);  // (no seed yet: McbTick deals it)
    case MCB_SOUNDS: return on && !g_rzSeed ? 1 : SnrSet(v);  // v3.106.0 SFX
    case MCB_ENDING: return (!on || McSaveCopyOnce()) && McbEnding(v);  // the save counts the ending: a copy first
    }
    return 0;
}
static void McbStock(void)  // every byte and switch back to the game's own, each by itself
{
    int i;
    g_mcbSafe302 = 0, g_mcbHideHud = 0;
    for (i = 0; i < MCB_FINDS + 3; ++i) {
        __try {
            if (i < MCB_FINDS) McbData(i, 1);
            else if (i == MCB_FINDS) McbMusic(0);
            else if (i == MCB_FINDS + 1) McbEnding(0);
            else SnrSet(0);  // v3.106.0 SFX
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    for (i = 0; i < MCB_N; ++i) g_mcbV[i] = kMcbSpec[i].def, g_mcbPend[i] = 0;
}
static void McbFaulted(const char *where)
{
    if (g_mcbFault) return;
    g_mcbFault = 1;
    McbStock();
    Log("menu: %s faulted: Safe Room 302, Drinks / Ampoules / Med Kits per Find, Hide HUD, Random Music, Random Sounds and Choose Ending are off for this session", where);
}
static float McbGet(int id) { return id >= 0 && id < MCB_N ? (float)g_mcbV[id] : 0.0f; }
static void McbSet(int id, float f, int save)
{
    int v;
    char b[16];
    if (id < 0 || id >= MCB_N || g_mcbFault) return;
    __try {
        v = (int)McSnap(f, (float)kMcbSpec[id].lo, (float)kMcbSpec[id].hi, (float)kMcbSpec[id].def);
        if (v != kMcbSpec[id].def && McbWhy(id)) return;
        if (id == MCB_ENDING && !save && v) return;  // (a preview of the word writes nothing: no copy while stepping through)
        g_mcbPend[id] = 0;
        if (!McbApply(id, v)) v = kMcbSpec[id].def, McbApply(id, v);
        g_mcbV[id] = v;
        if (!save || g_iniFallback) return;
        sprintf_s(b, sizeof b, "%d", v);
        if (!WritePrivateProfileStringA("Menu", kMcbSpec[id].key, b, g_iniPath) && LogQuota(&g_mcbLog, 20))
            Log("menu: [Menu] %s could not be saved (error %lu): it holds until the game ends", kMcbSpec[id].key, GetLastError());
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McbFaulted("a change");
    }
}

// ---------------------------------------------------------------- v3.106.0 SFX: Options > Gameplay > Randomizer > Random Music / Random Sounds
// The floating menu's two settings themselves: g_mcbV is the one value, McbSet puts it in force and writes [Menu], McbWhy refuses. Nothing is
// copied here but the values at Options open (yellow rows, "No" at the exit), as See Through Walls (walls.inc).
static const int kMcbOlId[2] = { MCB_MUSIC, MCB_SOUNDS };
static int g_mcbOlSnap[2];
static DWORD g_mcbOlVal[2][SNR_N], g_mcbOlLine[2][SNR_N], g_mcbOlOther, g_mcbOlOff;
static void McbOlIdsMake(void)
{
    if (g_mcbOlOther) return;
    g_mcbOlVal[0][0] = g_mcbOlVal[1][0] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_MUSIC_V_OFF);
    g_mcbOlVal[0][1] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_MUSIC_V_ON);
    g_mcbOlVal[1][1] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_SOUNDS_V_ENEMIES_AND_WORLD);
    g_mcbOlVal[1][2] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_SOUNDS_V_EVERYTHING);
    g_mcbOlLine[0][0] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_MUSIC_VD_OFF);
    g_mcbOlLine[0][1] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_MUSIC_VD_ON);
    g_mcbOlLine[1][0] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_SOUNDS_VD_OFF);
    g_mcbOlLine[1][1] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_SOUNDS_VD_ENEMIES_AND_WORLD);
    g_mcbOlLine[1][2] = (DWORD)Ol4Add(OLW_RANDO_RANDOM_SOUNDS_VD_EVERYTHING);
    g_mcbOlOff = (DWORD)Ol4Add(OLW_OFF_SESSION);
    g_mcbOlOther = (DWORD)Ol4Add(OLW_RANDO_USED_BY_MOD);
}
static int McbOlIn(int n)
{
    int v;
    if (McbWhy(kMcbOlId[n])) return GreyRowBuzz();
    v = StepValue(g_mcbV[kMcbOlId[n]], n ? SNR_N : 2);
    if (v >= 0) McbSet(kMcbOlId[n], (float)v, 1);
    return 0;
}
static int __cdecl McbOlMusicIn(BYTE *c, int k) { (void)c, (void)k; return McbOlIn(0); }
static int __cdecl McbOlSoundsIn(BYTE *c, int k) { (void)c, (void)k; return McbOlIn(1); }
static int McbOlDesc(int n)
{
    McbOlIdsMake();
    if (McbWhy(kMcbOlId[n])) return (int)(g_mcbFault ? g_mcbOlOff : g_mcbOlOther);
    return (int)g_mcbOlLine[n][g_mcbV[kMcbOlId[n]]];
}
static int __cdecl McbOlMusicGet(void) { return g_mcbV[MCB_MUSIC]; }
static int __cdecl McbOlSoundsGet(void) { return g_mcbV[MCB_SOUNDS]; }
static int __cdecl McbOlMusicDesc(void) { return McbOlDesc(0); }
static int __cdecl McbOlSoundsDesc(void) { return McbOlDesc(1); }
static void McbOlFillRow(int sounds, DWORD *r, int label)  // layout.inc OlSrcNew
{
    McbOlIdsMake();
    if (sounds) FillRow(r, McbOlSoundsIn, McbOlSoundsGet, g_mcbOlVal[1], SNR_N, label, McbOlSoundsDesc);
    else FillRow(r, McbOlMusicIn, McbOlMusicGet, g_mcbOlVal[0], 2, label, McbOlMusicDesc);
}
static int McbOlRowChanged(int sounds) { return g_snapOn && g_mcbV[kMcbOlId[sounds]] != g_mcbOlSnap[sounds]; }
static void McbOlSnapshot(void) { g_mcbOlSnap[0] = g_mcbV[MCB_MUSIC], g_mcbOlSnap[1] = g_mcbV[MCB_SOUNDS]; }
static void McbOlDiscard(void)  // Options: No at the exit
{
    int n;
    for (n = 0; n < 2; ++n)
        if (McbOlRowChanged(n)) McbSet(kMcbOlId[n], (float)g_mcbOlSnap[n], 1);
}
static int McbOlLkGrey(int page, int row)  // look.inc LkRowGrey: drawn grey
{
    const DWORD *t;
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    t = g_lpTable[page] + 7 * row;
    if (t[0] == (DWORD)(ULONG_PTR)McbOlMusicIn) return McbWhy(MCB_MUSIC) != NULL;
    return t[0] == (DWORD)(ULONG_PTR)McbOlSoundsIn && McbWhy(MCB_SOUNDS) != NULL;
}

// ---------------------------------------------------------------- the two actions
static int McbCopies(void)
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    int n = 0;
    _snprintf_s(p, sizeof p, _TRUNCATE, "%ssave\\sh4_copy_*.sav", g_dir);
    if ((h = FindFirstFileA(p, &fd)) == INVALID_HANDLE_VALUE) return 0;
    do ++n;
    while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}
// Copy My Save: the file the game saves to (its bank) -> save\sh4_copy_DATE_TIME[letter][_bankN].sav. 1 = made and read back equal
static int McbCopySave(void)
{
    char src[MAX_PATH], dst[MAX_PATH] = "", tmp[MAX_PATH], tail[24] = "", say[64];
    char *d = NULL;
    size_t n = 0;
    DWORD err = 0;
    SYSTEMTIME t;
    const char *why = NULL;
    const int bank = McSavePath(src, sizeof src);
    int k;
    if (bank > 1) sprintf_s(tail, sizeof tail, "_bank%d", bank);
    if (McbCopies() >= MCB_COPIES_MAX) why = "there are 10 copies already";
    else if (!ChrReadFile(src, &d, &n, &err)) why = "the save could not be read";
    else if (n != MCB_SAVE_SIZE) why = "its size is not a save file's";
    if (!why) {
        GetLocalTime(&t);
        for (k = 0; k < 26 && !why; ++k) {
            const char let[2] = { (char)(k ? 'a' + k : 0), 0 };
            if (_snprintf_s(dst, sizeof dst, _TRUNCATE, "%ssave\\sh4_copy_%04d%02d%02d_%02d%02d%02d%s%s.sav", g_dir, t.wYear, t.wMonth, t.wDay,
                            t.wHour, t.wMinute, t.wSecond, let, tail) < 0 || strcpy_s(tmp, sizeof tmp, dst) || strcat_s(tmp, sizeof tmp, ".tmp"))
                why = "the path is too long";
            else if (!ChrExists(dst) && !ChrExists(tmp)) break;
        }
        if (k == 26) why = "no free name";
        if (!why && !ChrWriteCopy(tmp, d, n, &err)) why = "the copy could not be written or read back equal";
        else if (!why && !MoveFileExA(tmp, dst, 0)) {  // (0: never over a file)
            err = GetLastError();
            DeleteFileA(tmp);  // (our own file, made a moment ago)
            why = "the copy could not get its name";
        }
    }
    if (d) free(d);
    if (why) {
        if (LogQuota(&g_mcbLog, 20)) Log("menu: Copy My Save: no copy of %s: %s (error %lu)", src, why, err);
        MfSay("No copy of the save was made");
        return 0;
    }
    Log("menu: Copy My Save: %s", dst);
    _snprintf_s(say, sizeof say, _TRUNCATE, "Copied: %s", strrchr(dst, '\\') + 1);
    MfSay(say);
    return 1;
}
static int McbUnlocked(void) { return MC_I(0x13D1A50) && MC_I(0x13D1A38) && MC_I(0x13D1A68); }
static const char *McbActWhy(int act, int arg)
{
    (void)arg;
    if (g_mcbFault) return kMcFault;
    if (act == MCBQ_UNLOCK) return !McInGame() ? kMcNoGame : McbUnlocked() ? "Already unlocked" : NULL;
    if (act == MCBQ_COPY) return !McSaveThere() ? "No save file yet" : McbCopies() >= MCB_COPIES_MAX ? "10 copies kept: delete one first" : NULL;
    return kMcHere;
}
static const char *McbActAsk(int act, int arg)
{
    (void)arg;
    return act == MCBQ_UNLOCK ? "Nurse and second outfit, All Weapons. Copies the save first." : NULL;
}
static int McbAct(int act, int arg, int amount)
{
    const char *why;
    (void)amount;
    __try {
        if ((why = McbActWhy(act, arg)) != NULL) {
            MfSay(why);
            if (LogQuota(&g_mcbWhyLog, 20)) Log("menu: %s refused: %s", act == MCBQ_UNLOCK ? "Unlock Extras" : "Copy My Save", why);
            return 0;
        }
        if (act == MCBQ_COPY) return McbCopySave();
        if (!McSaveCopyOnce()) return 0;  // (said and logged there)
        MC_I(0x13D1A50) = 1, MC_I(0x13D1A38) = 1, MC_I(0x13D1A68) = 1;  // nurse, second outfit, All Weapons
        Log("menu: Unlock Extras: the nurse outfit, the second outfit and All Weapons are unlocked; the game keeps them at its next save");
        MfSay("Unlocked. Save the game to keep them.");
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McbFaulted("an action");
        return 0;
    }
}

// ---------------------------------------------------------------- start and tick
static void McbLoad(void)
{
    char b[32], *end;
    int i;
    if (g_iniFallback || GetPrivateProfileIntA("Menu", "KeepCheats", 0, g_iniPath) != 1 || !GetPrivateProfileIntA("Menu", "Enabled", 1, g_iniPath)) return;  // v3.115.0 X2
    for (i = 0; i < MCB_N; ++i) {
        const McbSpec *s = &kMcbSpec[i];
        double v;
        if (!GetPrivateProfileStringA("Menu", s->key, "", b, sizeof b, g_iniPath)) continue;
        v = strtod(b, &end);
        if (end == b || *end) {
            Log("menu: [Menu] %s=%s is not a number: not used", s->key, b);
            continue;
        }
        g_mcbV[i] = (int)McSnap((float)v, (float)s->lo, (float)s->hi, (float)s->def);
        if (g_mcbV[i] != s->def) g_mcbPend[i] = 1, g_mcbAnyPend = 1;
    }
}
static void McbInstall(void)  // Init: nothing is written; the sites are only looked at
{
    int i, ok = 1;
    for (i = 0; i < MCB_FINDS; ++i) ok &= McPatchState(kMcbFind[i].p, kMcbFind[i].n, McRd) == MCP_STOCK;
    if (!ok ||
        McPatchState(g_mcbAsk, 2, McRd) != MCP_STOCK || McbMusicState() != 0 ||
        McPatchState(g_mcbLoadCall, 1, McRd) != MCP_STOCK)
        Log("menu: one of 005BF17C, 005BF180, 005BF184, 004F5551, 0044C6A0, 00547380, 0069CC28, 0041234A holds other bytes (another mod?): that row is grey");
}
static void McbTickC(void)
{
    int i;
    if (!McPlay() || !McInGame()) return;
    if (g_mcbAnyPend) {
        g_mcbAnyPend = 0;
        for (i = 0; i < MCB_N; ++i)
            if (g_mcbPend[i]) {
                g_mcbPend[i] = 0;
                if (!McbApply(i, g_mcbV[i])) {
                    Log("menu: [Menu] %s=%d was kept but cannot be used now: off", kMcbSpec[i].key, g_mcbV[i]);
                    g_mcbV[i] = kMcbSpec[i].def;
                }
            }
    }
    if (g_mcbV[MCB_MUSIC] && g_rzSeed && (!g_mcbDealt || g_mcbMusicSeed != (unsigned)g_rzSeed) && !McbMusic(1)) g_mcbV[MCB_MUSIC] = 0;  // a new seed: a new deal
    if (g_mcbV[MCB_SOUNDS] && g_rzSeed && g_snrSeed != (unsigned)g_rzSeed && !SnrSet(g_mcbV[MCB_SOUNDS])) g_mcbV[MCB_SOUNDS] = 0;  // v3.106.0 SFX
    if (g_mcbMusicAsk) McbMusicNow();
    for (i = 0; i < MCB_FINDS && !g_mcbHold; ++i)  // (a hold that a fault of the give cut short)
        if (g_mcbV[kMcbFindRow[i]] > 1 && McPatchState(kMcbFind[i].p, kMcbFind[i].n, McRd) == MCP_STOCK) McbData(i, g_mcbV[kMcbFindRow[i]]);
    g_mcbHold = 0;
}
static void McbTick(void)
{
    if (g_mcbFault) return;
    __try {
        McbTickC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McbFaulted("the tick");
    }
}
static void McbEnd(void)  // v3.106.0 SFX: the dll's end (FreeLibrary; no log): the call into this dll and both lists as the game has them
{
    __try {
        if (McbMusicState() == 1) McbMusic(0);
        SnrSet(0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
