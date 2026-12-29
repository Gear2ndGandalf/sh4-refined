// sndrand.inc: v3.106.0 SFX: Random Sounds (Random page, [Menu] RandomSounds). Included by menucheat_b.inc, whose switch, reasons and fault
// guard it uses. Game thread only; nothing runs per frame but one comparison of the seed (McbTickC).
// * The game's list is taken as it is only when its sum is the game's own; else the row says "Used by another mod" and nothing is written.
// * Written: only the rows that get another row's sound, and never an id. Off, New Seed, another value and the dll's end put exactly
//   those rows back first. A row that somebody else has changed since is left to them.
// * With Playable Eileen loaded her voice and her weapons' rows stay as they are: she reads and writes them herself (sndrand_sim.h).
static unsigned long g_snrStock[SNR_ROWS * SNR_WORDS], g_snrNow[SNR_ROWS * SNR_WORDS];
static short g_snrFrom[SNR_ROWS];
static int g_snrIn, g_snrPe;   // 1 = our deal is in the list; Playable Eileen was there at the deal
static unsigned g_snrSeed;     // its seed
static LONG g_snrLog;

static int SnrPe(void)
{
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    return ds && HasExport(ds, "SH4PE_Patches");
}
static int SnrRow(const unsigned long *list, int r, int from)  // row r of the list holds the sound of row `from`
{
    return list[r * SNR_WORDS] == g_snrStock[r * SNR_WORDS] &&
           !memcmp(list + r * SNR_WORDS + 1, g_snrStock + from * SNR_WORDS + 1, (SNR_WORDS - 1) * sizeof *list);
}
static int SnrState(void)  // 0 = the game's, 1 = our deal, 2 = somebody else's
{
    const unsigned long *const list = (const unsigned long *)SNR_AT;
    int r;
    if (g_snrIn) {
        for (r = 0; r < SNR_ROWS; ++r)
            if (g_snrFrom[r] != r && !SnrRow(list, r, g_snrFrom[r])) return 2;
        return 1;
    }
    return SnrSum(list, 0) == SNR_SUM || (SnrPe() && SnrSum(list, 1) == SNR_SUM_HERS) ? 0 : 2;
}
static int SnrPut(void)  // g_snrNow -> the list, in one piece
{
    return Poke(SNR_AT, g_snrNow, sizeof g_snrNow) && !memcmp((const void *)SNR_AT, g_snrNow, sizeof g_snrNow);
}
static int SnrSet(int mode)  // 1 = the list is as asked
{
    const unsigned seed = (unsigned)g_rzSeed;
    int r, n = 0, lost = 0;
    if (!mode && !g_snrIn) return 1;
    if (!g_snrIn && SnrState() == 2) {
        if (LogQuota(&g_snrLog, 10)) Log("menu: Random Sounds: the list of sounds at 006019D0 is not the game's (another mod, or the cheat table's Shuffle sounds): left as it is");
        return 0;
    }
    memcpy(g_snrNow, (const void *)SNR_AT, sizeof g_snrNow);
    if (g_snrIn) {  // the game's own first
        for (r = 0; r < SNR_ROWS; ++r) {
            if (g_snrFrom[r] == r) continue;
            if (SnrRow(g_snrNow, r, g_snrFrom[r])) memcpy(g_snrNow + r * SNR_WORDS, g_snrStock + r * SNR_WORDS, SNR_WORDS * sizeof *g_snrNow);
            else ++lost;
        }
        if (lost && LogQuota(&g_snrLog, 10)) Log("menu: Random Sounds: %d sounds were changed by another mod since: left to it", lost);
        if (!mode || lost) {
            r = SnrPut();
            g_snrIn = 0;
            LogV("menu: Random Sounds: off: the game's own sounds are back%s", r ? "" : " (not written)");
            return r && !mode;
        }
    } else {
        memcpy(g_snrStock, g_snrNow, sizeof g_snrStock);
    }
    g_snrPe = SnrPe();
    SnrDeal(g_snrStock, mode, g_snrPe, seed, g_snrFrom);
    SnrBuild(g_snrStock, g_snrFrom, g_snrNow);
    for (r = 0; r < SNR_ROWS; ++r) n += g_snrFrom[r] != r;
    g_snrIn = 1, g_snrSeed = seed;
    if (!SnrPut()) {
        if (LogQuota(&g_snrLog, 10)) Log("menu: Random Sounds: the list could not be written: off");
        for (r = 0; r < SNR_ROWS; ++r) memcpy(g_snrNow + r * SNR_WORDS, g_snrStock + r * SNR_WORDS, g_snrFrom[r] != r ? SNR_WORDS * sizeof *g_snrNow : 0);
        SnrPut();
        g_snrIn = 0;
        return 0;
    }
    LogV("menu: Random Sounds: %s, dealt from seed %u: %d of %d sounds are another's%s", mode == SNR_ALL ? "Everything" : "Enemies and World", seed, n,
         SNR_ROWS, g_snrPe && mode == SNR_ALL ? " (Playable Eileen's voice and weapons keep theirs)" : "");
    return 1;
}
