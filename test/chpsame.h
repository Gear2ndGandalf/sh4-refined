// v3.106.0 CHP: every chance of an ini as a few checksums; built with v3.105.0's sources (tree base_b2) it wrote test\chpsame_v3105.txt, built with
// today's (test\chpwalk_test.c) it must give the same. Uses the host of chpwalk_host.h, wtstore.inc and the memory ini (Sect, SectOf, g_ini).
#define SM_N 14
static unsigned long long SmAdd(unsigned long long h, long long v)
{
    int i;
    for (i = 0; i < 8; ++i) h = (h ^ (unsigned char)(v >> (8 * i))) * 1099511628211ull;
    return h;
}
static void SmSums(unsigned long long *o)
{
    int hers, l, r, i, n = 0;
    DtTable t;
    for (hers = 0; hers < 2; ++hers) {
        unsigned s[WT_N_MAX], e[WT_N_MAX];
        int tilt;
        g_maskI = g_maskS = hers ? WT_ALL(WT_N_ITEMS) : WT_ALL(WT_N_HENRY), g_maskE = WT_ALL(WT_N_ENEMIES);
        memset(g_wtCache, 0, sizeof g_wtCache), memset(s, 0, sizeof s);
        tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
        DtMenuTable(&t);
        for (l = 0; l < DROP_LEVELS; ++l) {
            unsigned long long h = 14695981039346656037ull;
            for (r = 0; r < DT_ROWS; ++r) {
                double p[DT_CELLS];
                memset(p, 0, sizeof p);
                if (l) DtNominal(&t, kDropRates[l].mult, r, s, tilt, p);
                for (i = 0; i < DT_CELLS; ++i) h = SmAdd(h, (long long)(p[i] * 1e9 + 0.5));
            }
            o[n++] = h;
        }
        memset(e, 0, sizeof e), WtGetEffective(WT_ITEMS, g_maskI, e);
        for (o[n] = 14695981039346656037ull, i = 0; i < WT_N_ITEMS; ++i) o[n] = SmAdd(SmAdd(o[n], e[i]), DtGetRar(&t, i));
        ++n;
    }
    {
        unsigned e[WT_N_MAX];
        memset(e, 0, sizeof e), WtGetEffective(WT_ENEMIES, g_maskE, e);
        for (o[n] = 14695981039346656037ull, i = 0; i < WT_N_ENEMIES; ++i) o[n] = SmAdd(o[n], e[i]);
        ++n;
        for (o[n] = 14695981039346656037ull, i = 0; i < WT_N_SUPPLY; ++i) o[n] = SmAdd(o[n], g_wtS[WT_SUPPLY][i]);
    }
}
static void SmLoad(void)
{
    int i;
    for (i = 0; i < WT_LISTS; ++i) WtReadList(i, 1);
    DtReadIni();
    memset(g_wtCache, 0, sizeof g_wtCache);
}
