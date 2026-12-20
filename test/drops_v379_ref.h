// v3.80 G1: the FROZEN reference of v3.79's rarity arithmetic: DtBandD, DtMasses, DtNominalRaw, DtNominal, DropWtMasses,
// DropWtBand, DropWtPickIn, DropWtBandsElig, DropDecideWC, DropDecideW, DropDecideFine, DropDecideRow copied verbatim from the
// unchanged v3.79 source (staging\v380\sb0\src), renamed Ref*; only the band counts are the old constants (three bands + the
// weapons = band 3) and `kWtItems[i].drop` reads RefDrop(i) (the old group of an entry). Never edit the bodies: the point of
// rarity_test.c is that the new code equals this one bit for bit under the default allocation. Included after drops.inc.
#ifndef DROPS_V379_REF_H
#define DROPS_V379_REF_H
#define REF_G 3   // v3.79: DTG_N = DRG_N
#define REF_W 4   // v3.79: DRW_N (three bands + weapons)
// v3.84 RC: the reference's allocation is v3.79's (the nine supplies' old classes, every weapon = band 3), no longer kWtItems[].drop, and its tilt
// sum D_g is taken over kWtDefSupply (the new T1' default shares; v3.79 took kWtLSupply). Nothing else of the frozen bodies changed.
static int RefDrop(int i)
{
    static const unsigned char kSup[9] = { WTD_COMMON, WTD_RARE, WTD_UNCOMMON, WTD_COMMON, WTD_COMMON, WTD_RARE, WTD_UNCOMMON, WTD_RARE, WTD_RARE };
    return i < 9 ? kSup[i] : REF_G;
}
static const unsigned kRefBandSalt[REF_W] = { 6, 2, 5, 13 };
static const int kRefBandOrder[REF_W] = { DRG_RARE, DRG_UNCOMMON, DRG_COMMON, REF_G };
// v3.79's class table (the three groups of kDropClassNormal)
static const float kRefClassNormal[DRC_N][REF_G] = {
    { 0.23854f, 0.01042f, 0.00104f }, { 0.20625f, 0.04167f, 0.00208f }, { 0.16146f, 0.08333f, 0.00521f }, { 0.10417f, 0.08333f, 0.0625f }, { 0.14584f, 0.08333f, 0.02083f },  // v3.83 DS: the data is the new x1 table (x 25/12); the algorithm stays v3.79's
};
static float RefClassChance(int level, int cls, int group)
{
    if (level <= 0 || level >= DROP_LEVELS || cls < 0 || cls >= DRC_N || group < 0 || group >= REF_G) return 0.0f;
    return kRefClassNormal[cls][group] * kDropRates[level].mult;
}

static unsigned RefBandD(int g)  // kWtDefSupply's sum over a band (v3.84 RC; was L_supply) (test-pinned in drops_test)
{
    unsigned d = 0;
    int i;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if (RefDrop(i) == g) d += kWtDefSupply[i];
    return d;
}

static float RefMasses(const float *ch, const unsigned *s, double *m)
{
    const float r = ch[DTG_RARE], n = ch[DTG_UNCOMMON], c = ch[DTG_COMMON], T = r + n + c;
    unsigned W[REF_G + 1] = { 0, 0, 0, 0 };
    double k[REF_G], sum = 0.0;
    int i, g;
    for (i = 0; i < WT_N_SUPPLY; ++i) W[RefDrop(i)] += s[i];
    m[REF_G] = (double)T * (W[REF_G] < WT_TOTAL ? W[REF_G] : WT_TOTAL) / (double)WT_TOTAL;
    for (g = 0; g < REF_G; ++g) {
        const unsigned d = RefBandD(g);
        k[g] = d ? (double)ch[g] * W[g] / d : 0.0;
        sum += k[g];
    }
    for (g = 0; g < REF_G; ++g) m[g] = sum > 0.0 ? ((double)T - m[REF_G]) * k[g] / sum : 0.0;
    return T;
}

static double RefNominalRaw(const DtTable *t, float mult, int row, const unsigned *s, int tilt, double *p)
{
    double sum = 0.0;
    int i;
    for (i = 0; i < DT_CELLS; ++i) p[i] = 0.0;
    if (row < 0 || row >= DT_ROWS) return 0.0;
    {
        float ch[REF_G], T;
        double m[REF_G + 1], band[REF_G + 1] = { 0, 0, 0, 0 };
        int g;
        for (g = 0; g < REF_G; ++g) ch[g] = DtChanceF(t->num[row][g]) * mult;
        T = RefMasses(ch, s, m);
        for (i = 0; i < DT_CELLS; ++i)
            band[RefDrop(i)] += s[i];  // v3.79 R3: every item (was: not the never-drop ones)
        for (i = 0; i < DT_CELLS; ++i) {
            const int b = RefDrop(i);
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

static double RefNominal(const DtTable *t, float mult, int row, const unsigned *s, int tilt, double *p)
{
    double sum = RefNominalRaw(t, mult, row, s, tilt, p);
    int i;
    if (sum > 1.0) {
        for (i = 0; i < DT_CELLS; ++i) p[i] /= sum;
        sum = 1.0;
    }
    return sum;
}

static float RefWtMasses(int level, int cls, const unsigned *s, double *m)
{
    float ch[REF_G];  // v3.78 DT378: the arithmetic moved to droptable_sim.h RefMasses (the same operations, the row's chances may replace the class's)
    int g;
    for (g = 0; g < REF_G; ++g) ch[g] = RefClassChance(level, cls, g);
    return RefMasses(ch, s, m);
}

static int RefWtBand(const double *m, double x, WtMask bands)
{
    double acc = 0.0;
    int j, last = -1;
    for (j = 0; j < REF_W; ++j) {
        const int g = kRefBandOrder[j];
        if (!(bands >> g & 1u) || !(m[g] > 0.0)) continue;
        acc += m[g];
        last = g;
        if (x < acc) return g;
    }
    return last;
}

static int RefWtPickIn(const unsigned *s, WtMask elig, int band, float u, int *nElig, unsigned *total)
{
    unsigned t = 0, acc = 0, x;
    int i, n = 0;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if ((elig >> i & 1u) && s[i] && (band < 0 || RefDrop(i) == band)) t += s[i], ++n;
    *nElig = n, *total = t;
    if (!t) return -1;
    x = (unsigned)((double)u * t);
    if (x >= t) x = t - 1;
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        if (!(elig >> i & 1u) || !s[i] || (band >= 0 && RefDrop(i) != band)) continue;
        acc += s[i];
        if (x < acc) return i;
    }
    return -1;
}

static WtMask RefWtBandsElig(const unsigned *s, WtMask elig)
{
    WtMask b = 0;
    int i;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if ((elig >> i & 1u) && s[i]) b |= WT_BIT(RefDrop(i));
    return b;
}

static int RefDecideWC(int level, int cls, const float *ch, unsigned key, const DropWtIn *in, DropWtOut *o)
{
    double m[REF_W];
    float u, T;
    int band, e;
    memset(o, 0, sizeof *o);
    o->band = o->from = o->entry = -1;
    o->path = in->legacy && !ch ? DWP_LEGACY : in->tilt ? DWP_TILT : DWP_FLAT;
    if (level <= 0 || level >= DROP_LEVELS || cls < 0 || cls >= DRC_N) return 0;
    if (in->legacy && !ch) {
        const int item = DropDecideClass(level, cls, key, in->owned);
        o->outcome = item ? DWO_ITEM : DWO_LOST;
        o->band = item ? DropGroupOf(item) : -1;
        o->entry = item ? WtItemIndex(item) : -1;
        return item;
    }
    u = DropU01(key, 12);
    if (ch) T = RefMasses(ch, in->s, m);
    else T = RefWtMasses(level, cls, in->s, m);
    if (!(u < T)) {
        o->outcome = DWO_LOST;
        return 0;
    }
    if (!in->tilt) {  // ClassTilt 0: one stage over the whole list, P(item) = its share of the eligible ones
        e = RefWtPickIn(in->s, in->elig, -1, DropU01(key, DROP_SALT_FLAT), &o->nElig, &o->total);
        if (e < 0) {
            o->outcome = DWO_NONE;
            return 0;
        }
        o->outcome = DWO_ITEM, o->entry = e, o->band = RefDrop(e), o->share = in->s[e];
        return kWtSupply[e].item;
    }
    band = RefWtBand(m, (double)u, WT_ALL(REF_W));
    if (band < 0 || !(RefWtBandsElig(in->s, in->elig) >> band & 1u)) {  // nothing eligible there: redraw the band
        const WtMask ok = RefWtBandsElig(in->s, in->elig);
        double sum = 0.0;
        int g;
        for (g = 0; g < REF_W; ++g)
            if ((ok >> g & 1u) && m[g] > 0.0) sum += m[g];
        o->from = band;
        if (!(sum > 0.0)) {
            o->outcome = DWO_NONE;
            return 0;
        }
        band = RefWtBand(m, (double)DropU01(key, DROP_SALT_REDRAW) * sum, ok);
        if (band < 0) {
            o->outcome = DWO_NONE;
            return 0;
        }
    }
    o->band = band;
    e = RefWtPickIn(in->s, in->elig, band, DropU01(key, kRefBandSalt[band]), &o->nElig, &o->total);
    if (e < 0) {  // (cannot happen: the band holds an eligible entry)
        o->outcome = DWO_NONE;
        return 0;
    }
    o->outcome = DWO_ITEM, o->entry = e, o->share = in->s[e];
    return kWtSupply[e].item;
}

static int RefDecideW(int level, int cls, unsigned key, const DropWtIn *in, DropWtOut *o)
{
    return RefDecideWC(level, cls, NULL, key, in, o);
}

static int RefDecideFine(int level, const DtTable *tb, int row, unsigned key, const DropWtIn *in, DropWtOut *o)
{
    double p[DT_CELLS], bs[REF_W] = { 0, 0, 0, 0 }, sum, tot = 0.0, x, acc = 0.0;
    WtMask ok = 0;
    float u;
    int i, band, e = -1, n = 0;
    memset(o, 0, sizeof *o);
    o->band = o->from = o->entry = -1;
    o->path = DWP_FINE;
    if (level <= 0 || level >= DROP_LEVELS) return 0;
    sum = RefNominal(tb, kDropRates[level].mult, row, in->s, in->tilt != 0, p);
    u = DropU01(key, 12);
    if (!(u < sum)) {
        o->outcome = DWO_LOST;
        return 0;
    }
    for (i = 0; i < DT_CELLS; ++i) {
        bs[RefDrop(i)] += p[i];
        if (p[i] > 0.0 && (in->elig >> i & 1u)) ok |= WT_BIT(RefDrop(i));
    }
    band = RefWtBand(bs, (double)u, WT_ALL(REF_W));
    if (band < 0 || !(ok >> band & 1u)) {
        double s2 = 0.0;
        int g;
        for (g = 0; g < REF_W; ++g)
            if ((ok >> g & 1u) && bs[g] > 0.0) s2 += bs[g];
        o->from = band;
        if (!(s2 > 0.0)) {
            o->outcome = DWO_NONE;
            return 0;
        }
        band = RefWtBand(bs, (double)DropU01(key, DROP_SALT_REDRAW) * s2, ok);
        if (band < 0) {
            o->outcome = DWO_NONE;
            return 0;
        }
    }
    o->band = band;
    for (i = 0; i < DT_CELLS; ++i)
        if (RefDrop(i) == band && p[i] > 0.0 && (in->elig >> i & 1u)) tot += p[i], ++n;
    if (!(tot > 0.0)) {  // (cannot happen: the band holds an eligible entry)
        o->outcome = DWO_NONE;
        return 0;
    }
    x = (double)DropU01(key, kRefBandSalt[band]) * tot;
    for (i = 0; i < DT_CELLS; ++i) {
        if (RefDrop(i) != band || !(p[i] > 0.0) || !(in->elig >> i & 1u)) continue;
        acc += p[i];
        e = i;
        if (x < acc) break;
    }
    o->outcome = DWO_ITEM, o->entry = e, o->nElig = n;
    o->share = (unsigned)(p[e] * 1000000.0 + 0.5), o->total = (unsigned)(tot * 1000000.0 + 0.5);
    return kWtItems[e].item;
}

static int RefDecideRow(int level, int cls, const DtTable *tb, int row, unsigned key, const DropWtIn *in, DropWtOut *o)
{
    DropWtIn w;
    float ch[REF_G];
    int g;
    if (!tb || row < 0 || row >= DT_ROWS || DtRowIsDefault(tb, row) || level <= 0 || level >= DROP_LEVELS)
        return RefDecideW(level, cls, key, in, o);
    w = *in;
    if (w.legacy) w.tilt = 1;
    w.legacy = 0;
    if (DtRowHasCells(tb, row)) return RefDecideFine(level, tb, row, key, &w, o);
    for (g = 0; g < REF_G; ++g) ch[g] = DtChanceF(tb->num[row][g]) * kDropRates[level].mult;
    return RefDecideWC(level, cls, ch, key, &w, o);
}

#endif
