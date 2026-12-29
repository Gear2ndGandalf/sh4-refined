// v3.105.0 EILEEN WPN: Playable Eileen's five weapons (0x80..0x84) in the item randomizer, the game's side of rzhers_sim.h (the plan). Included by
// randomizer.inc after RzOwned. Game thread, except RzhHere / RzhFind (the Options rows ask them too). Notes: staging\v3105in\eileen_weapons.
//
// Hers are in only while her dll has both exports, says she is the one played (SH4PE_Enabled 1) and has something to find (SH4PE_WeaponsToFind,
// bit k = 0x80 + k: to be found in this game and not hers yet); never in a One Weapon game. Her own spots stay in the pool when she has all
// five (RzhSpotsNow). Else everything is v3.104.0's.
// Models: eil_arms.bin (file 0x5A) holds all five; the item table 0x62D5E0 names it for the gun and the crop. The rows of the other three are
// pointed at it while hers are in and the file is really resident, and put back when not (old words checked both ways).
static volatile LONG g_dropModelOk;                                         // drops.inc: 0x4F4710 / 0x4F4750 / 0x5736D0 are the stock code (the same object)
static int EnmEnsureFileKeys(const unsigned *keys, int n, int *loadedKb);  // enemies.inc: the file loader (room load only)
typedef int(__cdecl *RzhOnFn)(void);
typedef unsigned(__cdecl *RzhFindFn)(void);
static RzhOnFn g_rzhOnFn;
static RzhFindFn g_rzhFindFn;
static int g_rzhKnown, g_rzhFault, g_rzhRows;  // g_rzhRows: the three model rows are ours now
static unsigned g_rzhFindSeen;                 // the find bits of the last room load (the "found" line)
static int g_rzhPlaced[WT_N_HERS], g_rzhGot[WT_N_HERS], g_rzhRefused, g_rzhKb;
static volatile LONG g_rzhQuota;
static void RzhResolve(void)  // once a second at most, until her dll is there
{
    static DWORD s_next;
    static int s_tried;
    HMODULE ds;
    if (g_rzhKnown || (s_tried && (LONG)(GetTickCount() - s_next) < 0)) return;
    s_tried = 1, s_next = GetTickCount() + 1000;
    if (!(ds = GetModuleHandleA("dsound.dll")) || !HasExport(ds, "SH4PE_Patches")) return;
    if (HasExport(ds, "SH4PE_Enabled")) g_rzhOnFn = (RzhOnFn)(void *)GetProcAddress(ds, "SH4PE_Enabled");
    if (HasExport(ds, "SH4PE_WeaponsToFind")) g_rzhFindFn = (RzhFindFn)(void *)GetProcAddress(ds, "SH4PE_WeaponsToFind");
    g_rzhKnown = 1;
    Log("eileen's weapons: Playable Eileen %s", g_rzhOnFn && g_rzhFindFn ? "says which of hers are to be found (SH4PE_WeaponsToFind): while she is played they join the item randomizer" :
        "has no SH4PE_WeaponsToFind (before v1.53.0): hers stay where the game puts them");
}
static int RzhAsk(unsigned *find)  // 1 = Eileen is played and the exports are there
{
    int on = 0;
    *find = 0;
    RzhResolve();
    if (!g_rzhOnFn || !g_rzhFindFn || g_rzhFault) return 0;
    __try {
        on = g_rzhOnFn() == 1;
        if (on) *find = g_rzhFindFn() & ((1u << WT_N_HERS) - 1u);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rzhFault = 1, on = 0, *find = 0;
        LogAnomaly("eileen's weapons", "a fault in Playable Eileen's exports: hers are out for this session");
    }
    return on;
}
static int RzhHere(void) { unsigned f; return RzhAsk(&f); }
static int RzhDropsNow(void) { return RzItemsMode() != RZI_OFF && RzhHere(); }  // wtstore.inc WtSupplyShares
static unsigned RzhFind(void) { unsigned f; RzhAsk(&f); return f; }
static int RzhResident(unsigned handle)  // the game's own resolver
{
    __try {
        return g_dropModelOk && ((void *(__cdecl *)(unsigned))0x5736D0)(handle) != NULL;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
static int RzhRowsSet(int ours)  // the three model rows: ours (eil_arms.bin) or the stock words; returns how many hold what was asked
{
    int k, n = 0;
    for (k = 0; k < RZ_HERS_ROWS; ++k) {
        const RzHersRow *const r = &kRzHersRows[k];
        const unsigned m0 = ours ? r->model : r->newModel, t0 = ours ? r->tex : r->newTex, m1 = ours ? r->newModel : r->model, t1 = ours ? r->newTex : r->tex;
        const unsigned va = RzHersRowVa(RzWindow(), r->item, m0, t0);
        if (va) {
            InterlockedExchange((volatile LONG *)(ULONG_PTR)va, (LONG)m1);
            InterlockedExchange((volatile LONG *)(ULONG_PTR)(va + 4), (LONG)t1);
            ++n;
        } else {
            n += RzHersRowVa(RzWindow(), r->item, m1, t1) != 0;  // (already so)
        }
    }
    return n;
}
// before a room's script: want = hers are in. 1 = all five models are resident and every row names them
static int RzhModels(int want)
{
    int ok = 0, kb = 0, n;
    __try {
        if (want && !(ok = RzhResident(RZ_HERS_PROBE)) && g_dropModelOk && g_enmInstalled) {
            static const unsigned kKeys[2] = { RZ_HERS_PROBE, 0xF001F05Au };
            ok = EnmEnsureFileKeys(kKeys, 2, &kb) && RzhResident(RZ_HERS_PROBE);
            g_rzhKb += kb;
            if (LogQuota(&g_rzhQuota, 200)) Log("eileen's weapons: eil_arms.bin %s (%d KB)", ok ? "loaded" : "could not be loaded: hers stay where the game puts them", kb);
        }
        if (want && ok) {
            n = RzhRowsSet(1);
            g_rzhRows = 1;
            if (n == RZ_HERS_ROWS) return 1;
            if (LogQuota(&g_rzhQuota, 200)) Log("eileen's weapons: the item table 0062D5E0 is not the stock one (%d of 3 rows): hers stay where the game puts them", n);
        }
        if (g_rzhRows) RzhRowsSet(0), g_rzhRows = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rzhFault = 1;
        LogAnomaly("eileen's weapons", "a fault at her model rows (code %08lX): hers are out for this session", GetExceptionCode());
    }
    return 0;
}
static int g_rzhChain;  // the chain's own spot asks only while no chain was taken (rando_sim.h RzChainCondVa); 1 = our word stands there
static void RzhChainSpot(int ours)
{
    __try {
        const unsigned va = ours == g_rzhChain || *(const unsigned *)(ULONG_PTR)RZ_CHAIN_COND != RZ_CHAIN_CODE ? 0 : RzChainCondVa(RzWindow(), ours ? 0u : RZ_CHAIN_COND);
        if (va) InterlockedExchange((volatile LONG *)(ULONG_PTR)va, ours ? (LONG)RZ_CHAIN_COND : 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_rzhChain = ours;  // (a foreign word: left alone, and not looked at again)
}
static void RzhUninstall(void)  // the dll goes: the stock rows
{
    __try {
        RzhChainSpot(0);
        if (g_rzhRows) RzhRowsSet(0), g_rzhRows = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
// once a room load, before every early return of the items: the find bits, the models, the "found" line. *find = what may be placed (0 = hers are out)
static int g_rzhSpots;  // this room load's plan: her own spots are in the pool
static void RzhRoom(int itemsOn, unsigned *find)
{
    const int here = RzhAsk(find);
    const unsigned all = *find;
    int k, models;
    if (here && RzInGame())
        for (k = 0; k < WT_N_HERS; ++k)
            if ((g_rzhFindSeen >> k & 1u) && !(*find >> k & 1u) && *(volatile const BYTE *)(ULONG_PTR)(0x13D7FF8u + 0x80u + (unsigned)k)) {
                ++g_rzhGot[k];
                if (LogQuota(&g_rzhQuota, 200)) Log("eileen's weapons: %s found", RzItemName(0x80 + k));
            }
    g_rzhFindSeen = here ? *find : 0;
    if (here && !g_rzhFault) RzhChainSpot(1);  // (also with Items Off: a chain found before stays the only one)
    *find = RzhInNow(here && !g_rzhFault, itemsOn, RzGameMode(), g_psReady, 1, *find);
    models = RzhModels(*find != 0);
    *find = RzhInNow(1, 1, 0, 1, models, *find);
    g_rzhSpots = RzhSpotsNow(here && !g_rzhFault, itemsOn, RzGameMode(), g_psReady, models, all);
}
static unsigned g_rzhNow;  // the find bits of this room load's plan (RzBeforeScriptC sets it; 0 = hers are out)
// the plan's shares: Henry's as v3.104.0 (hers left out), hers behind them on his scale. Returns WtPlanShares' flags for Henry's part
static int RzhPlanShares(WtMask E, unsigned K, unsigned *out)
{
    const int flags = WtPlanShares(WT_ITEMS, E & ~WT_HERS_MASK, K, out);
    unsigned all[WT_N_MAX];
    if ((E & WT_HERS_MASK) && !(WtPlanShares(WT_ITEMS, E, K, all) & WTP_EMPTY)) WtHersScale(all, out);
    return flags;
}
static int RzhAny(const unsigned *e)
{
    int k, n = 0;
    for (k = WT_N_HENRY; k < WT_N_ITEMS; ++k) n += e[k] != 0;
    return n;
}
static void RzhPlanIn(RzPlanIn *in, int stage, int mode)  // after the owners' mask: hers into E, the player's 0 % and the test key
{
    unsigned all[WT_N_MAX];
    int k;
    WtHersMask(&in->E, NULL, 1, g_rzhNow != 0, in->gameMode, g_rzhNow, mode == RZP_WORLD ? RzhElsewhere(stage) : 0, 0);
    in->hersOn = g_rzhSpots;
    if (!g_rzhNow) return;
    in->force = g_rzhForceIni.n ? &g_rzhForceIni : NULL;
    WtGetEffective(WT_ITEMS, WT_ALL(WT_N_ITEMS), all);
    for (k = 0; k < WT_N_HERS; ++k)
        if (all[WT_N_HENRY + k]) in->hersShare |= 1u << k;
}
static void RzhPlanLog(int stage, int v, const RzScan *sc, const RzPlanStat *s)  // with the plan's line (once a world visit / change)
{
    static const char *const kHow[] = { "", "promised", "drawn", "in its own spot", "by the test key", "no free slot here: the next world takes it", "promised, one of the last free spots" };
    int k, o = 0, home[WT_N_HERS];
    char t[500];
    if (!g_rzhNow) return;
    t[0] = 0;
    RzhHomes((unsigned)g_rzSeed, home);
    for (k = 0; k < WT_N_HERS; ++k) {
        const int i = s->hersSlot[k];
        if (i >= 0) o += sprintf_s(t + o, sizeof t - o, "%s%s at %d:%02d bit %d (%s)", o ? ", " : "", RzItemName(0x80 + k), stage, sc->s[i].room, sc->s[i].taken, kHow[s->hersHow[k]]);
        else if (s->hersHow[k] == RZH_NOSLOT) o += sprintf_s(t + o, sizeof t - o, "%s%s: %s", o ? ", " : "", RzItemName(0x80 + k), kHow[RZH_NOSLOT]);
    }
    Log("eileen's weapons: stage %d visit %d: to find %02X, homes %d %d %d %d %d (world 0..10: bag gun stick crop chain): %s", stage, v, g_rzhNow, home[0], home[1],
        home[2], home[3], home[4], o ? t : "none here");
}
static void RzhMenuMask(WtMask *E, unsigned char *why, int inGame, int stage, int worldOn)  // Item Spawns' rows
{
    unsigned find;
    const int here = RzhAsk(&find);
    WtHersMask(E, why, inGame, here, RzGameMode(), find, worldOn ? RzhElsewhere(stage) : 0, 0);
}
static void RzhSessionLine(void)
{
    int k, o = 0, n = 0;
    char t[300];
    t[0] = 0;
    for (k = 0; k < WT_N_HERS; ++k)
        if (g_rzhPlaced[k] || g_rzhGot[k]) ++n, o += sprintf_s(t + o, sizeof t - o, "%s%s laid %d found %d", o ? ", " : "", RzItemName(0x80 + k), g_rzhPlaced[k], g_rzhGot[k]);
    if (n || g_rzhRefused) Log("eileen's weapons: session: %s; %d refused, %d KB loaded", n ? t : "none laid", g_rzhRefused, g_rzhKb);
}
