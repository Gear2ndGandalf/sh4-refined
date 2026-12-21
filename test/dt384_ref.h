// v3.85 SH: the v3.84.1 per-class arithmetic, FROZEN as a reference (copied verbatim from v3.84.1's src\droptable_sim.h DtMasses /
// DtNominalRaw / DtNominal, renamed Ref384*). The v3.85 per-item model must equal it at the default settings (the default shares and
// allocation, any row numbers, any level, hand-set cells): share385_test.c and rarity_test.c pin that. Include after droptable_sim.h.
#ifndef DT384_REF_H
#define DT384_REF_H
// v3.85 CAL (task item 5): the proof "the model equals v3.84.1" is made with v3.84.1's OWN classes and default shares injected (the new
// defaults are tested separately by fixed vectors: share385_test.c TestNewDefaults). The including test defines WT_CONST empty before
// weights_sim.h so kWtItems[].drop and kWtDefSupply are writable; Ref384Inject() swaps in v3.84.1's, Ref384Restore() puts the v3.85 ones back.
// (kDtClassNum is unchanged by CAL = v3.84.1's rows = kDtOldClassNum384, so it needs no swap.)
static const unsigned char kRef384Drop[34] = { WTD_COMMON, WTD_LEGENDARY, WTD_UNCOMMON, WTD_COMMON, WTD_UNCOMMON, WTD_MYTHIC, WTD_UNCOMMON, WTD_MYTHIC, WTD_MYTHIC,
    WTD_COMMON, WTD_COMMON, WTD_UNCOMMON, WTD_COMMON, WTD_RARE, WTD_RARE, WTD_LEGENDARY, WTD_UNCOMMON,
    WTD_UNCOMMON, WTD_UNCOMMON, WTD_UNCOMMON, WTD_UNCOMMON, WTD_COMMON,
    WTD_COMMON, WTD_COMMON, WTD_COMMON, WTD_COMMON, WTD_COMMON, WTD_COMMON, WTD_COMMON,
    WTD_COMMON, WTD_RARE, WTD_RARE, WTD_UNCOMMON, WTD_COMMON };
static unsigned char g_ref384SaveDrop[34];
static unsigned g_ref384SaveSh[34];
static void Ref384Inject(void)
{
    int i;
    for (i = 0; i < 34; ++i) {
        g_ref384SaveDrop[i] = kWtItems[i].drop, g_ref384SaveSh[i] = kWtDefSupply[i];
        kWtItems[i].drop = kRef384Drop[i], kWtDefSupply[i] = kWtOldDefSupply384[i];
    }
}
static void Ref384Restore(void)
{
    int i;
    for (i = 0; i < 34; ++i) kWtItems[i].drop = g_ref384SaveDrop[i], kWtDefSupply[i] = g_ref384SaveSh[i];
}
static float Ref384Masses(const float *ch, const unsigned *s, const unsigned char *rar, double *m)
{
    const float r = ch[DTG_RARE], n = ch[DTG_UNCOMMON], c = ch[DTG_COMMON];
    float T = r + n + c;
    unsigned W[DTG_N + 1] = { 0 }, D[DTG_N + 1] = { 0 };
    double k[DTG_N], sum = 0.0;
    int i, g;
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        g = DtRar(rar, i);
        if (g < 0 || g > DTG_N) continue;
        W[g] += s[i];
        D[g] += kWtDefSupply[i];
    }
    if (W[DTG_LEGENDARY]) T += ch[DTG_LEGENDARY];
    if (W[DTG_MYTHIC]) T += ch[DTG_MYTHIC];
    m[DTG_N] = (double)T * (W[DTG_N] < WT_TOTAL ? W[DTG_N] : WT_TOTAL) / (double)WT_TOTAL;
    for (g = 0; g < DTG_N; ++g) {
        k[g] = D[g] && W[g] ? (double)ch[g] * W[g] / D[g] : W[g] ? (double)ch[g] : 0.0;
        sum += k[g];
    }
    for (g = 0; g < DTG_N; ++g) m[g] = sum > 0.0 ? ((double)T - m[DTG_N]) * k[g] / sum : 0.0;
    return T;
}
static double Ref384NominalRaw(const DtTable *t, float mult, int row, const unsigned *s, int tilt, double *p)
{
    double sum = 0.0;
    int i;
    for (i = 0; i < DT_CELLS; ++i) p[i] = 0.0;
    if (row < 0 || row >= DT_ROWS) return 0.0;
    {
        float ch[DTG_N], T;
        double m[DTG_N + 1], band[DTG_N + 1] = { 0 };
        int g;
        for (g = 0; g < DTG_N; ++g) ch[g] = DtChanceF(t->num[row][g]) * mult;
        T = Ref384Masses(ch, s, t->rar, m);
        for (i = 0; i < DT_CELLS; ++i)
            band[DtRar(t->rar, i)] += s[i];
        for (i = 0; i < DT_CELLS; ++i) {
            const int b = DtRar(t->rar, i);
            if (tilt) p[i] = band[b] > 0.0 ? m[b] * s[i] / band[b] : 0.0;
            else p[i] = (double)T * s[i] / (double)WT_TOTAL;
        }
    }
    for (i = 0; i < DT_CELLS; ++i) {
        if (t->cell[row][i] >= 0) p[i] = (double)t->cell[row][i] / 100000.0 * (double)mult;
        sum += p[i];
    }
    return sum;
}
static double Ref384Nominal(const DtTable *t, float mult, int row, const unsigned *s, int tilt, double *p)
{
    double sum = Ref384NominalRaw(t, mult, row, s, tilt, p);
    int i;
    if (sum > 1.0) {
        for (i = 0; i < DT_CELLS; ++i) p[i] /= sum;
        sum = 1.0;
    }
    return sum;
}
#endif
