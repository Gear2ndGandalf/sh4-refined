// v3.78 DT378: native test of src\droptable_sim.h and the new draw of src\drops.inc (DropDecideRow). Build and run:
// test\build_droptable_test.cmd. Gates: the shipped table = v3.77.1's draws (legacy path 1 against DropDecideClass, weighted path 2
// against a verbatim copy of v3.77.1's weighted code kept below as Ref*), parse / format, DtRowOf, DtNominal, the fine path's
// frequencies, the edit API's clamp, the two ini sections.
#define _CRT_SECURE_NO_WARNINGS
#define WT_CONST  // v3.105.0 EILEEN WPN: hersout.h (before weights_sim.h)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define DROP_PURE_ONLY
#include "../src/drops.inc"

static int g_fail, g_n;
static void Check(int ok, const char *what)
{
    ++g_n;
    if (!ok) ++g_fail, printf("FAIL  %s\n", what);
}
static void Say(const char *what, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++g_fail; }

// ---- v3.84 FIX3: the reference of path 2 = tilt T1' (NOTES_RC "The tilt T1'"; v3.77.1's three-class code it replaced is retired
// on purpose: five classes, weapons in the classes, the tilt against the DEFAULT shares). Written here from the definition, not a
// call of DtMasses: W[g] = every stored share whose item's class (the default allocation) is g, the weapons' band included; D[g] =
// kWtDefSupply's sum over the same items; T = (r + u) + c, + L / + M only when that class holds a share (float, in that order);
// the weapons' band takes T x min(W_wpn, 10000) / 10000; class g's weight k = ch x W / D (ch when D = 0, 0 when W = 0); the rest
// of T is split by k. ch = the five chances after the level factor.
static float RefMassesT1(const float *ch, const unsigned *s, double *m)
{
    unsigned W[DRW_N], D[DRW_N];
    double k[DRG_N], ksum = 0.0;
    float T;
    int i, g;
    for (g = 0; g < DRW_N; ++g) W[g] = D[g] = 0;
    for (i = 0; i < WT_N_SUPPLY; ++i) W[kWtItems[i].drop] += s[i], D[kWtItems[i].drop] += kWtDefSupply[i];
    T = ch[DRG_RARE] + ch[DRG_UNCOMMON] + ch[DRG_COMMON];
    if (W[DRG_LEGENDARY]) T += ch[DRG_LEGENDARY];
    if (W[DRG_MYTHIC]) T += ch[DRG_MYTHIC];
    m[DRG_WEAPON] = (double)T * (W[DRG_WEAPON] < WT_TOTAL ? W[DRG_WEAPON] : WT_TOTAL) / (double)WT_TOTAL;
    for (g = 0; g < DRG_N; ++g) {
        k[g] = !W[g] ? 0.0 : D[g] ? (double)ch[g] * W[g] / D[g] : (double)ch[g];
        ksum += k[g];
    }
    for (g = 0; g < DRG_N; ++g) m[g] = ksum > 0.0 ? ((double)T - m[DRG_WEAPON]) * k[g] / ksum : 0.0;
    return T;
}
// ch: NULL = the class's chances; else the row's (for the edited-row reference)
static int RefDecideW(int level, int cls, const float *ch, unsigned key, const DropWtIn *in, int forceW)
{
    double m[DRW_N];
    float u, T, cc[DRG_N];
    int band, e, nE, g0;
    unsigned tot;
    if (level <= 0 || level >= DROP_LEVELS || cls < 0 || cls >= DRC_N) return 0;
    if (in->legacy && !forceW) return DropDecideClass(level, cls, key, in->owned);
    u = DropU01(key, 12);
    for (g0 = 0; g0 < DRG_N; ++g0) cc[g0] = ch ? ch[g0] : kDropClassNormal[cls][g0] * kDropRates[level].mult;  // (the five chances)
    T = RefMassesT1(cc, in->s, m);
    if (!(u < T)) return 0;
    if (!in->tilt) {
        e = DropWtPickIn(in->s, NULL, in->elig, -1, DropU01(key, DROP_SALT_FLAT), &nE, &tot);
        return e < 0 ? 0 : kWtSupply[e].item;
    }
    band = DropWtBand(m, (double)u, WT_ALL(DRW_N));
    if (band < 0 || !(DropWtBandsElig(in->s, NULL, in->elig) >> band & 1u)) {
        const WtMask ok = DropWtBandsElig(in->s, NULL, in->elig);
        double sum = 0.0;
        int g;
        for (g = 0; g < DRW_N; ++g)
            if ((ok >> g & 1u) && m[g] > 0.0) sum += m[g];
        if (!(sum > 0.0)) return 0;
        band = DropWtBand(m, (double)DropU01(key, DROP_SALT_REDRAW) * sum, ok);
        if (band < 0) return 0;
    }
    e = DropWtPickIn(in->s, NULL, in->elig, band, DropU01(key, kDropBandSalt[band]), &nE, &tot);
    return e < 0 ? 0 : kWtSupply[e].item;
}

// ---- v3.85 SH: the reference of the per-item roll (PLAN_385 "The model"), written from the definition, not a call of DtItemP: an item in its
// default class gets ch x s / (the default shares of its default class); a moved item ch / (the count of its new class's default members with a
// share) x s / its default share; the Weapon band T x min(W, 10000) / 10000 by share; ClassTilt 0 T x s / 10000; cells replace; scaled to 1.
static double RefP(const float *ch, const unsigned *s, const unsigned char *rar, const int *cells, float mult, int tilt, double *p)
{
    unsigned W[DRW_N] = { 0 };
    double sum = 0.0;
    float T;
    int i, j;
    for (i = 0; i < WT_N_SUPPLY; ++i) W[rar ? rar[i] : kWtItems[i].drop] += s[i];
    T = ch[DRG_RARE] + ch[DRG_UNCOMMON] + ch[DRG_COMMON];
    if (W[DRG_LEGENDARY]) T += ch[DRG_LEGENDARY];
    if (W[DRG_MYTHIC]) T += ch[DRG_MYTHIC];
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        const int g = rar ? rar[i] : kWtItems[i].drop, dg = kWtItems[i].drop;
        unsigned d = 0, n = 0;
        for (j = 0; j < WT_N_SUPPLY; ++j)
            if (kWtItems[j].drop == g) d += kWtDefSupply[j], n += kWtDefSupply[j] > 0;
        if (!tilt) p[i] = (double)T * s[i] / 10000.0;
        else if (g == DRG_WEAPON) p[i] = W[g] ? (double)T * (W[g] < 10000u ? W[g] : 10000u) / 10000.0 * s[i] / W[g] : 0.0;
        else if (g == dg || !kWtDefSupply[i]) p[i] = d ? (double)ch[g] * s[i] / d : 0.0;
        else if (n) p[i] = (double)ch[g] / n * s[i] / kWtDefSupply[i];
        else {
            unsigned d0 = 0;
            for (j = 0; j < WT_N_SUPPLY; ++j)
                if (kWtItems[j].drop == dg) d0 += kWtDefSupply[j];
            p[i] = d0 ? (double)ch[g] * s[i] / d0 : 0.0;
        }
        if (cells && cells[i] >= 0) p[i] = cells[i] / 100000.0 * mult;
        sum += p[i];
    }
    if (sum > 1.0) {
        for (i = 0; i < WT_N_SUPPLY; ++i) p[i] /= sum;
        sum = 1.0;
    }
    return sum;
}
// the decision: u (draw 12) walks every item's p in the order mythic, legendary, rare, uncommon, common, weapons (list order inside); the
// item hit drops when eligible; an ineligible one = no drop; ch NULL = the class's chances; row's cells / allocation from tb (NULL = defaults)
static int RefDecideP(int level, int cls, const float *ch, const DtTable *tb, int row, unsigned key, const DropWtIn *in)
{
    static const int ord[DRW_N] = { DRG_MYTHIC, DRG_LEGENDARY, DRG_RARE, DRG_UNCOMMON, DRG_COMMON, DRG_WEAPON };
    double p[DT_CELLS], sum, acc = 0.0;
    float cc[DRG_N], u;
    const unsigned char *rar = tb ? tb->rar : NULL;
    int g, j, i, e = -1;
    if (level <= 0 || level >= DROP_LEVELS || cls < 0 || cls >= DRC_N) return 0;
    for (g = 0; g < DRG_N; ++g) cc[g] = ch ? ch[g] : kDropClassNormal[cls][g] * kDropRates[level].mult;
    sum = RefP(cc, in->s, rar, tb && row >= 0 ? tb->cell[row] : NULL, kDropRates[level].mult, in->tilt, p);
    u = DropU01(key, 12);
    if (!((double)u < sum)) return 0;
    for (j = 0; j < DRW_N && e < 0; ++j)
        for (i = 0; i < DT_CELLS; ++i) {
            if ((rar ? rar[i] : kWtItems[i].drop) != ord[j] || !(p[i] > 0.0)) continue;
            acc += p[i];
            if ((double)u < acc) { e = i; break; }
        }
    if (e < 0) return -1;  // (rounding: flagged, never expected)
    return (in->elig >> e & 1u) ? kWtItems[e].item : 0;
}
static unsigned g_def[WT_N_MAX];  // kWtDefSupply (the default shares)
static unsigned KeyOf(int i, int salt) { return DropHash4((unsigned)i, 0x77u + (unsigned)salt, 0xD7u, 0x3Au); }
static WtMask EligAll(void) { return WT_ALL(WT_N_SUPPLY); }  // v3.79 R3: Pistol and Torch too
static void ShareSets(unsigned legacy[WT_N_MAX], unsigned custom[WT_N_MAX])
{
    int i, w = 0;
    for (i = 0; i < WT_N_MAX; ++i) legacy[i] = kWtLSupply[i], custom[i] = 0;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if (!(kWtItems[i].flags & WTF_WEAPON)) custom[i] = kWtLSupply[i] / 2u;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if (kWtItems[i].flags & WTF_WEAPON) custom[i] = 200u, ++w;
    (void)w;
}

static void TestDefaults(void)
{
    int k, g, r, ok = 1;
    for (k = 0; k < DTK_N; ++k)
        for (g = 0; g < DTG_N; ++g) ok &= DtChanceF(kDtClassNum[k][g]) == kDropClassNormal[k][g];
    Say("the default numbers are kDropClassNormal bit for bit (5 classes x 3)", ok);
    ok = DTK_WEAK == 0 && DRC_WEAK == 0 && DTK_STRONG == 1 && DRC_STRONG == 1 && DTK_GHOST == 2 && DRC_GHOST == 2 && DTK_NAMED == 3 && DRC_NAMED == 3 &&
         DTK_WALTER == 4 && DRC_WALTER == 4 && DTG_COMMON == 0 && DRG_COMMON == 0 && DTG_UNCOMMON == 1 && DRG_UNCOMMON == 1 && DTG_RARE == 2 && DRG_RARE == 2;
    Say("DTK_* / DTG_* are DRC_* / DRG_* (also a compile-time check in drops.inc)", ok);
    {
        static const char *const want[DT_ROWS] = { "Hummer", "SnifferDog", "SnifferDog2", "TwinVictim", "TwinVictim2", "GumHead", "GumHead2",
            "Tremer", "Wheelchair", "Whitestool", "Victim01", "Victim04", "Victim10", "Victim12", "Victim13", "Victim14", "Cynthia",
            "Jasper", "Andrew", "Richard", "Walter", "WallMan", "WallMan2", "WallMan3", "Wheelchair2", "Patient" };
        ok = DT_ROWS == 26;
        for (r = 0; r < DT_ROWS; ++r) ok &= !strcmp(DtRowKey(r), want[r]);
        Say("26 rows: the 21 Enemy Types keys, then WallMan, WallMan2, WallMan3, Wheelchair2, Patient", ok);
    }
    {
        DtTable t;
        DtInit(&t);
        ok = DtAllDefault(&t) && !t.dirty;
        for (r = 0; r < DT_ROWS; ++r) {
            const int c = kDtRowClass[r];
            const float any = c == DTK_NONE ? 0.0f : DtChanceF(t.num[r][0]) + DtChanceF(t.num[r][1]) + DtChanceF(t.num[r][2]) + DtChanceF(t.num[r][3]) + DtChanceF(t.num[r][4]);
            ok &= c == DTK_NONE ? (any == 0.0f) : (fabs(any - 0.25f) < 1e-6);
        }
        Say("a fresh table is all default and every row but Whitestool totals 25 % on Normal (v3.83 DS: was 12 %; v3.84 RC: five cells C U R L M)", ok);
    }
}
static void TestParse(void)
{
    unsigned n[3];
    int sc, i, ok, v;
    static const char *const kGood[] = { "11.45, 0.5, 0.05", "0,0,0", "100;0;0", " 5 , 4 ; 3 ", "9.9,2,0.1", "0.001,0.002,0.003", "33.333,33.333,33.334" };
    static const char *const kBad[] = { "11.45, 0.5", "1,2,3,4", "a,b,c", "-1,2,3", "1,2,", ",1,2", "1,,2", "101,0,0", "1.0005,1,1", "nan,1,1", "1e1,1,1",
        "", "1 2 3", "+1,2,3", "1.,2,3", ".5,1,1", "1,2,3x", "0x10,1,1", "1,2;3;4" };
    char b[96];
    for (i = 0; i < (int)(sizeof kGood / sizeof kGood[0]); ++i) {
        ok = DtParseRow(kGood[i], n, &sc);
        Check(ok, kGood[i]);
        if (ok) {
            unsigned m[3];
            DtFormatRow(n, b, sizeof b);
            Check(DtParseRow(b, m, &sc) && !memcmp(n, m, sizeof n) && !sc, "format then parse is the same row");
        }
    }
    for (i = 0; i < (int)(sizeof kBad / sizeof kBad[0]); ++i) Check(!DtParseRow(kBad[i], n, &sc), kBad[i]);
    ok = DtParseRow("11.45, 0.5, 0.05", n, &sc) && n[0] == 11450 && n[1] == 500 && n[2] == 50 && !sc;
    DtFormatRow(n, b, sizeof b);
    ok &= !strcmp(b, "11.45, 0.5, 0.05");
    Say("the shipped row text round trips to itself", ok);
    ok = DtParseRow("60, 50, 40", n, &sc) && sc && n[0] + n[1] + n[2] <= 100000 && n[0] + n[1] + n[2] >= 99997 && n[0] > n[1] && n[1] > n[2];
    Say("a row above 100 % is scaled to 100 % (flag set, ratios kept)", ok);
    ok = DtParseRow("100, 100, 100", n, &sc) && sc && n[0] == 33333 && n[1] == 33333;
    Say("100 / 100 / 100 scales to thirds", ok);
    ok = DtParseCell("6", &v) && v == 6000 && DtParseCell(" 0.0125 ", &v) == 0 && DtParseCell("0.01", &v) && v == 10 && DtParseCell("100", &v) && v == 100000 &&
         !DtParseCell("100.001", &v) && !DtParseCell("-1", &v) && !DtParseCell("", &v) && !DtParseCell("1,2", &v) && !DtParseCell("abc", &v);
    Say("DtParseCell: one number 0 .. 100, three decimals", ok);
    {
        int r, it;
        ok = DtCellKey("Hummer.Drink", &r, &it) && r == 0 && it == 0 && DtCellKey(" walter . sword ", &r, &it) && r == 20 && kWtItems[it].item == 0x05 &&
             DtCellKey("PATIENT.Iron9", &r, &it) && r == 25 && !DtCellKey("Hummer", &r, &it) && !DtCellKey("Nobody.Drink", &r, &it) && !DtCellKey("Hummer.Nothing", &r, &it);
        Say("DtCellKey: <Enemy>.<Item>, case ignored, both names from the tables", ok);
    }
    for (i = 0, ok = 1; i < 100000; i += 7) {
        char t[24];
        unsigned x;
        DtFormatNum((unsigned)i, t, sizeof t);
        ok &= DtNumOf(t, &x) && x == (unsigned)i;
    }
    Say("DtFormatNum: the shortest form round-trips for every 7th value of 0 .. 100000 (14286 values)", ok);
}
static void TestRowOf(void)
{
    int r, ok = 1, i;
    for (r = 0; r < 10; ++r) ok &= DtRowOf(kWtEnemies[r].type, kWtEnemies[r].variant, -1, 0) == r;
    Say("DtRowOf: the ten monster entries by (type, variant)", ok);
    for (r = 10; r < 16; ++r) ok &= DtRowOf(kWtEnemies[r].type, kWtEnemies[r].variant, -1, 1) == r;
    Say("DtRowOf: the six Victims as ghosts", ok);
    for (i = 0, ok = 1; i < 5; ++i) ok &= DtRowOf(0x0C + i, 0, i, 0) == 16 + i && DtRowOf(0x0C, 1, i, 1) == 16 + i;
    Say("DtRowOf: a named ghost / Walter by ident (a copy carries the ident too)", ok);
    ok = DtRowOf(5, 0, -1, 0) == DTR_WALLMAN && DtRowOf(5, 1, -1, 0) == DTR_WALLMAN2 && DtRowOf(5, 2, -1, 0) == DTR_WALLMAN3 &&
         DtRowOf(6, 1, -1, 0) == DTR_WHEELCHAIR2 && DtRowOf(0x11, 0, -1, 1) == DTR_PATIENT && DtRowOf(0x11, 3, -1, 1) == DTR_PATIENT;
    Say("DtRowOf: Wall Man x3, the second Wheelchair and the Patient", ok);
    ok = DtRowOf(3, 1, -1, 0) == -1 && DtRowOf(0x0A, 2, -1, 0) == -1 && DtRowOf(4, 0, -1, 0) == -1 && DtRowOf(0x10, 0, -1, 0) == -1 &&
         DtRowOf(0x0B, 5, -1, 1) == -1 && DtRowOf(0x0C, 0, -1, 1) == -1 && DtRowOf(0x0D, 0, -1, 1) == -1 && DtRowOf(0x0E, 0, -1, 1) == -1 &&
         DtRowOf(0x0F, 0, -1, 1) == -1 && DtRowOf(0x11, 0, -1, 0) == -1 && DtRowOf(-1, 0, -1, 0) == -1;
    Say("DtRowOf: misses give -1 (an unknown variant, a retyped story ghost with no ident, the Patient as a non-ghost)", ok);
    ok = DtRowOf(0x0B, 1, -1, 1) == 13 && DtRowOf(0x0D, 1, -1, 1) == 11 && DtRowOf(0x0C, 1, -1, 1) == 14;
    Say("DtRowOf: Victim12 = 0B/1, Victim04 = 0D/1, Victim13 = 0C/1", ok);
}
static void TestDefaultTable(void)
{
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX];
    DtTable tb;
    long long n1 = 0, bad1 = 0, n2 = 0, bad2 = 0, n3 = 0, bad3 = 0;
    int row, level, owned, i;
    ShareSets(legacy, custom);
    DtInit(&tb);
    for (row = 0; row < DT_ROWS; ++row) {
        const int cls = kDtRowClass[row] == DTK_NONE ? DRC_WEAK : (int)kDtRowClass[row];
        for (level = 1; level <= 3; ++level)
            for (owned = 0; owned <= 3; ++owned)
                for (i = 0; i < 2000; ++i) {
                    const unsigned key = KeyOf(i, row * 4 + owned);
                    DropWtIn in;
                    DropWtOut o;
                    int a, b;
                    memset(&in, 0, sizeof in);
                    // path 1 (v3.85 SH: was v3.64's draw, retired): the default shares, every item eligible but the guns' needs
                    in.s = g_def, in.legacy = 1, in.tilt = 1, in.owned = owned, in.elig = EligAll() & ~(owned & 1 ? 0 : WT_BIT(WtItemIndex(0x14)));
                    a = DropDecideRow(level, cls, &tb, row, key, &in, &o);
                    b = RefDecideP(level, kDtRowClass[row] == DTK_NONE ? cls : cls, NULL, &tb, row, key, &in);
                    if (kDtRowClass[row] == DTK_NONE) b = 0;  // Whitestool: its row is 0 everywhere
                    ++n1, bad1 += a != b;
                    // path 2: a non-default weight set (weapons on), ClassTilt 1 and ClassTilt 0
                    in.s = custom, in.legacy = 0, in.tilt = 1, in.owned = owned;
                    in.elig = EligAll() & ~((owned & DROP_NEED_PISTOL) ? 0 : WtItemMaskOfFlags(WTF_NEED_PISTOL)) &
                              ~((owned & DROP_NEED_REVOLVER) ? 0 : WtItemMaskOfFlags(WTF_NEED_REVOLVER));
                    a = DropDecideRow(level, cls, &tb, row, key, &in, &o);
                    b = kDtRowClass[row] == DTK_NONE ? 0 : RefDecideP(level, cls, NULL, &tb, row, key, &in);
                    ++n2, bad2 += a != b;
                    in.tilt = 0;
                    a = DropDecideRow(level, cls, &tb, row, key, &in, &o);
                    b = kDtRowClass[row] == DTK_NONE ? 0 : RefDecideP(level, cls, NULL, &tb, row, key, &in);
                    ++n3, bad3 += a != b;
                }
    }
    printf("      path 1: %lld decisions, %lld differ; path 2 (ClassTilt 1): %lld, %lld differ; path 2 (ClassTilt 0): %lld, %lld differ\n", n1, bad1, n2, bad2, n3, bad3);
    Say("default table, default shares (the legacy flag ignored): every decision = the v3.85 per-item reference (26 rows x 3 levels x 4 masks x 2000 keys)", bad1 == 0 && n1 >= 26 * 3 * 4 * 2000);
    Say("default table, custom weights (ClassTilt 1): every decision = the v3.85 per-item reference (ineligible = no drop)", bad2 == 0 && n2 >= 26 * 3 * 4 * 2000);
    Say("default table, custom weights (ClassTilt 0): every decision = the v3.85 per-item reference (ineligible = no drop)", bad3 == 0 && n3 >= 26 * 3 * 4 * 2000);
}
static void TestEditedRow(void)  // path 2 with a changed row = the weighted code with the row's chances
{
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX];
    DtTable tb;
    long long n = 0, bad = 0, hits = 0;
    int level, i, tilt, leg;
    ShareSets(legacy, custom);
    DtInit(&tb);
    tb.num[0][0] = 20000, tb.num[0][1] = 3000, tb.num[0][2] = 700;  // Hummer
    for (level = 1; level <= 3; ++level)
        for (leg = 0; leg < 2; ++leg)
            for (tilt = 0; tilt < 2; ++tilt)
                for (i = 0; i < 6000; ++i) {
                    const unsigned key = KeyOf(i, 99);
                    DropWtIn in;
                    DropWtOut o;
                    float ch[DRG_N];
                    int a, b, g;
                    memset(&in, 0, sizeof in);
                    in.s = leg ? legacy : custom, in.legacy = leg, in.tilt = leg ? 1 : tilt, in.owned = 3, in.elig = EligAll();
                    for (g = 0; g < DRG_N; ++g) ch[g] = DtChanceF(tb.num[0][g]) * kDropRates[level].mult;  // (20, 3, 0.7 + the row's L / M)
                    a = DropDecideRow(level, DRC_WEAK, &tb, 0, key, &in, &o);
                    b = RefDecideP(level, DRC_WEAK, ch, &tb, 0, key, &in);  // v3.85 SH
                    ++n, bad += a != b, hits += a != 0;
                }
    printf("      edited row: %lld decisions, %lld differ, %lld drops\n", n, bad, hits);
    Say("an edited row = the v3.85 per-item reference with the row's five chances (the legacy flag ignored)", bad == 0 && hits > 1000);
}
// 3 sigma for the "any item" total; 4 sigma for each of the 34 items (about 200 item comparisons run: at 3 sigma one would fail by
// chance in most runs, whatever the keys)
static int ZOkS(double f, double p, double n, double sig) { const double sd = sqrt(p * (1.0 - p) / n); return p <= 0.0 ? f == 0.0 : fabs(f - p) <= sig * sd + 1e-12; }
static int ZOk(double f, double p, double n) { return ZOkS(f, p, n, 3.0); }
static int ZOk4(double f, double p, double n) { return ZOkS(f, p, n, 4.0); }
static void TestNominal(void)
{
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX];
    const unsigned *sets[2];
    DtTable tb;
    double p[DT_CELLS], p2[DT_CELLS], sum, sum2;
    int si, row, i, ok;
    ShareSets(legacy, custom);
    sets[0] = legacy, sets[1] = custom;
    DtInit(&tb);
    // 1. v3.85 SH: no cell, the DEFAULT shares: the sum is the row's five numbers (25 %; Whitestool 0); any other list: the per-item
    // reference (no renormalisation to the row total: a hand-set list changes the sum)
    for (row = 0, ok = 1; row < DT_ROWS; ++row) {
        sum = DtNominal(&tb, 1.0f, row, g_def, 1, p);
        ok &= row == 9 ? sum == 0.0 : fabs(sum - 0.25) < 1e-6;
    }
    for (si = 0; si < 2; ++si)
        for (row = 0; row < DT_ROWS; ++row) {
            float ch[DRG_N];
            int g;
            for (g = 0; g < DRG_N; ++g) ch[g] = DtChanceF(tb.num[row][g]);
            sum = DtNominal(&tb, 1.0f, row, sets[si], 1, p);
            sum2 = RefP(ch, sets[si], NULL, NULL, 1.0f, 1, p2);
            ok &= fabs(sum - sum2) < 1e-12;
            for (i = 0; i < DT_CELLS; ++i) ok &= p[i] >= 0.0 && fabs(p[i] - p2[i]) < 1e-12;
        }
    Say("DtNominal without a cell: the default shares sum to the row's numbers (25 %; Whitestool 0); other lists = the per-item reference", ok);
    sum = DtNominal(&tb, 1.0f, 0, legacy, 1, p);
    ok = fabs(p[WtItemIndex(0x09)] - (double)DtChanceF(21250) * kWtLSupply[WtItemIndex(0x09)] / DtBandD(DTG_COMMON)) < 1e-12 &&
         (kWtLSupply[WtItemIndex(0x14)] != 0 || p[WtItemIndex(0x14)] == 0.0);
    Say("DtNominal with the v3.64 shares: Drink = common x its share / the default common shares (no renormalisation); a 0 share = 0", ok);
    // 2. one cell changes only that item and the sum
    for (si = 0, ok = 1; si < 2; ++si) {
        sum = DtNominal(&tb, 1.0f, 3, sets[si], 1, p);
        for (i = 0; i < DT_CELLS; ++i) {
            DtTable w = tb;
            int j;
            w.cell[3][i] = 4000;  // 4 %
            sum2 = DtNominal(&w, 1.0f, 3, sets[si], 1, p2);
            for (j = 0; j < DT_CELLS; ++j) ok &= j == i ? fabs(p2[j] - 0.04) < 1e-12 : p2[j] == p[j];
            ok &= fabs(sum2 - (sum - p[i] + 0.04)) < 1e-12;
        }
    }
    Say("one hand-set cell changes only its item and the sum (every item, both weight sets)", ok);
    {
        DtTable w = tb;
        w.cell[3][WtItemIndex(0x01)] = 1;
        w.cell[3][WtItemIndex(0x01)] = 5000;
        {   // v3.85 CAL: on the default shares (the v3.64 list's p passes 100 % at x2 on this row and DtNominal scales it)
            unsigned defs[WT_N_MAX];
            int q;
            for (q = 0; q < WT_N_MAX; ++q) defs[q] = q < WT_N_SUPPLY ? kWtDefSupply[q] : 0;
            sum2 = DtNominal(&w, 2.0f, 3, defs, 1, p2);
            sum = DtNominal(&tb, 2.0f, 3, defs, 1, p);
        }
        Say("a cell is multiplied by the level factor (Abundant x2: 5 % -> 10 %)", fabs(p2[WtItemIndex(0x01)] - 0.10) < 1e-12 && fabs(sum2 - (sum - p[WtItemIndex(0x01)] + 0.10)) < 1e-12);
    }
    {
        DtTable w = tb;
        for (i = 0; i < DT_CELLS; ++i) w.cell[0][i] = 100000;
        sum = DtNominal(&w, 2.0f, 0, custom, 1, p);
        for (i = 0, sum2 = 0.0; i < DT_CELLS; ++i) sum2 += p[i];
        Say("the sum never passes 1.0 (every cell at 100 %, Abundant): scaled down to exactly 1", sum == 1.0 && fabs(sum2 - 1.0) < 1e-12);
        w = tb;
        w.cell[0][0] = 100000;
        w.cell[0][WtItemIndex(0x0B)] = 100000;
        {
            const double raw = DtNominalRaw(&w, 1.0f, 0, legacy, 1, p2);
            sum = DtNominal(&w, 1.0f, 0, legacy, 1, p);
            Say("two cells at 100 % scale everything down by the raw sum (the cells equal, the sum exactly 1)", raw > 2.0 && fabs(p[0] - 1.0 / raw) < 1e-12 && p[0] == p[WtItemIndex(0x0B)] && sum == 1.0);
        }
    }
    {
        DtTable w = tb;
        w.cell[0][WtItemIndex(0x10)] = 50000;  // v3.79 R3: Pistol (and the Torch) count like every other item
        w.cell[0][WtItemIndex(0x34)] = 2000;
        sum = DtNominal(&w, 1.0f, 0, kWtDefSupply, 1, p);  // v3.85 CAL2: the defaults (the custom set's 200 bp weapons / L_supply halves now overshoot D_g (1538 .. 2549) and the row scales down)
        Say("a Pistol / Torch cell counts like any other (v3.79 R3)", fabs(p[WtItemIndex(0x10)] - 0.5) < 1e-12 && fabs(p[WtItemIndex(0x34)] - 0.02) < 1e-12 && sum <= 1.0);
    }
    // 3. the weighted path's frequencies against p (no cell), 200000 keys, everything eligible
    for (si = 0; si < 2; ++si) {
        long long cnt[DT_CELLS], any = 0;
        const int N = 200000, rows[3] = { 0, 3, 16 };
        int ri;
        for (ri = 0; ri < 3; ++ri) {
            DropWtIn in;
            DropWtOut o;
            memset(cnt, 0, sizeof cnt), any = 0;
            memset(&in, 0, sizeof in);
            in.s = sets[si], in.legacy = 0, in.tilt = 1, in.owned = 3, in.elig = EligAll();
            sum = DtNominal(&tb, 1.0f, rows[ri], sets[si], 1, p);
            for (i = 0; i < N; ++i) {
                const int it = DropDecideRow(DROP_NORMAL, (int)kDtRowClass[rows[ri]], &tb, rows[ri], KeyOf(i, 1005 + ri + 10 * si), &in, &o);
                if (it) ++cnt[WtItemIndex(it)], ++any;
            }
            for (i = 0, ok = 1; i < DT_CELLS; ++i) {
                const int z = ZOk4((double)cnt[i] / N, p[i], N);
                if (!z) printf("      item %s: %.5f vs p %.5f\n", kWtItems[i].key, (double)cnt[i] / N, p[i]);
                ok &= z;
            }
            ok &= ZOk((double)any / N, sum, N);
            { char w[300]; sprintf(w, "weighted path frequencies match DtNominal within 3 sigma (any) / 4 sigma (each item) (set %d, row %s, any %.4f vs %.4f)", si, DtRowKey(rows[ri]), (double)any / N, sum); Say(w, ok); }
        }
    }
}
static void TestFine(void)
{
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX];
    const unsigned *sets[2];
    int si, i, ok, ri;
    ShareSets(legacy, custom);
    sets[0] = legacy, sets[1] = custom;
    for (si = 0; si < 2; ++si)
        for (ri = 0; ri < 2; ++ri) {
            DtTable tb;
            DropWtIn in;
            DropWtOut o;
            long long cnt[DT_CELLS], any = 0;
            double p[DT_CELLS], sum;
            const int N = 200000, row = ri ? 16 : 0;
            DtInit(&tb);
            tb.cell[row][WtItemIndex(0x09)] = 6000;   // Drink 6 %
            tb.cell[row][WtItemIndex(0x05)] = 2500;   // Sword 2.5 %
            tb.cell[row][WtItemIndex(0x14)] = 1000;   // Bat 1 % (a weapon cell)
            sum = DtNominal(&tb, 1.0f, row, sets[si], 1, p);
            memset(&in, 0, sizeof in);
            in.s = sets[si], in.legacy = si == 0, in.tilt = 1, in.owned = 3, in.elig = EligAll();
            memset(cnt, 0, sizeof cnt);
            for (i = 0; i < N; ++i) {
                const int it = DropDecideRow(DROP_NORMAL, DRC_WEAK, &tb, row, KeyOf(i, 31 + ri), &in, &o);
                if (it) ++cnt[WtItemIndex(it)], ++any;
                if (i == 0) Check(o.path == DWP_FINE, "the path is DWP_FINE");
            }
            for (i = 0, ok = 1; i < DT_CELLS; ++i) ok &= ZOk4((double)cnt[i] / N, p[i], N);
            ok &= ZOk((double)any / N, sum, N);
            { char w[300]; sprintf(w, "fine path frequencies match p within 3 sigma (any) / 4 sigma (each item) (weights %s, row %s; any %.4f vs %.4f; Drink %.4f vs %.4f)", si ? "custom" : "legacy", DtRowKey(row), (double)any / N, sum, (double)cnt[0] / N, p[0]); Say(w, ok); }
            // one item ineligible (the Kit, a common-less case): its chance goes to its band's others, the total stays
            in.elig = EligAll() & ~WT_BIT(WtItemIndex(0x0B));
            memset(cnt, 0, sizeof cnt), any = 0;
            for (i = 0; i < N; ++i) {
                const int it = DropDecideRow(DROP_NORMAL, DRC_WEAK, &tb, row, KeyOf(i, 31 + ri), &in, &o);
                if (it) ++cnt[WtItemIndex(it)], ++any;
            }
            ok = cnt[WtItemIndex(0x0B)] == 0 && ZOk((double)any / N, sum - p[WtItemIndex(0x0B)], N);  // v3.85 SH: its part is No Drop
            { char w[300]; sprintf(w, "fine path with the Kit ineligible: its part goes to No Drop (any %.4f vs %.4f) and the Kit never drops", (double)any / N, sum - p[WtItemIndex(0x0B)]); Say(w, ok); }
            // a whole band ineligible (all the uncommon: Kit, Candle): redrawn among the others, total kept
            in.elig = EligAll() & ~(WT_BIT(WtItemIndex(0x0B)) | WT_BIT(WtItemIndex(0x04)));
            memset(cnt, 0, sizeof cnt), any = 0;
            for (i = 0; i < N; ++i) {
                const int it = DropDecideRow(DROP_NORMAL, DRC_WEAK, &tb, row, KeyOf(i, 31 + ri), &in, &o);
                if (it) ++cnt[WtItemIndex(it)], ++any;
            }
            ok = cnt[WtItemIndex(0x0B)] == 0 && cnt[WtItemIndex(0x04)] == 0 && ZOk((double)any / N, sum - p[WtItemIndex(0x0B)] - p[WtItemIndex(0x04)], N);
            { char w[300]; sprintf(w, "fine path with Kit and Candle ineligible: no redraw, their parts go to No Drop (any %.4f vs %.4f)", (double)any / N, sum - p[WtItemIndex(0x0B)] - p[WtItemIndex(0x04)]); Say(w, ok); }
            // nothing eligible at all: no drop, outcome NONE when the roll wins
            in.elig = 0;
            {
                int none = 0, drops = 0;
                for (i = 0; i < 20000; ++i) {
                    drops += DropDecideRow(DROP_NORMAL, DRC_WEAK, &tb, row, KeyOf(i, 31), &in, &o) != 0;
                    none += o.outcome == DWO_NONE;
                }
                Say("fine path with nothing eligible: no drop, 'nothing eligible' when the roll wins", drops == 0 && none > 500);
            }
        }
    {   // the Supply Drops Off / bad level
        DtTable tb;
        DropWtIn in;
        DropWtOut o;
        DtInit(&tb);
        tb.cell[0][0] = 5000;
        memset(&in, 0, sizeof in);
        in.s = legacy, in.legacy = 1, in.tilt = 1, in.elig = EligAll();
        Say("fine path: level Off gives no drop", DropDecideRow(DROP_OFF, DRC_WEAK, &tb, 0, 12345u, &in, &o) == 0);
    }
}
static void TestEditApi(void)
{
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX];
    unsigned defs[WT_N_MAX];  // v3.85 CAL: the edit arithmetic is pinned on the DEFAULT shares (the v3.64 list tilts Drink 1.58 x at the new classes, so a 50 % number no longer fits)
    DtTable t;
    int v, ok, i;
    double p[DT_CELLS];
    ShareSets(legacy, custom);
    { int q; for (q = 0; q < WT_N_MAX; ++q) defs[q] = q < WT_N_SUPPLY ? kWtDefSupply[q] : 0; }
    DtInit(&t);
    v = DtSetNum(&t, 0, DTG_COMMON, 50000, defs, 1);
    Say("a number up to 100 % is stored when the total fits (Hummer common 50 %)", v == 50000 && t.dirty && t.num[0][0] == 50000);
    v = DtSetNum(&t, 0, DTG_COMMON, 100000, defs, 1);
    // v3.84 FIX3: the room left = 100 % - the row's other four numbers (3 + 0.6 + 0.1 + 0.05: under T1' the L / M chances count, as
    // their classes hold a v3.64 share: Ampoule / the Mythic three); was >= 98 with v3.83's three-number rows (the retired arithmetic)
    {
        const long room = 100000L - (long)t.num[0][1] - (long)t.num[0][2] - (long)t.num[0][3] - (long)t.num[0][4];
        ok = DtFits(&t, 0, defs, 1) && DtAnyItemNormal(&t, 0, defs, 1) <= 1.0 + 1e-9 && v == (int)t.num[0][0] && labs((long)v - room) <= 1 && room == 96250;
    }
    Say("a number past the room left is clamped to the largest that fits (the row's total stays <= 100 %)", ok);
    {
        DtTable w = t;  // v3.85 SH: the five numbers never pass 100 % together (the room clamp); p's sum may be lower with a hand-set list
        Say("... and one more thousandth would not fit (DtSetNum keeps the room's value)", DtSetNum(&w, 0, DTG_COMMON, v + 1, defs, 1) == v);
    }
    v = DtSetNum(&t, 0, DTG_RARE, 5000, defs, 1);
    Say("a number when the row is full is clamped to what is left", DtFits(&t, 0, defs, 1) && v < 5000);
    DtInit(&t);
    v = DtSetCell(&t, 3, WtItemIndex(0x09), 100000, custom, 1);
    ok = v > 0 && v <= 100000 && DtFits(&t, 3, custom, 1);
    {
        DtTable w = t;
        w.cell[3][WtItemIndex(0x09)] = v + 1;
        ok &= v == 100000 || !DtFits(&w, 3, custom, 1);
    }
    Say("a cell at 100 % is stored (or clamped to the largest that fits)", ok);
    v = DtSetCell(&t, 3, WtItemIndex(0x01), 100000, custom, 1);
    ok = DtFits(&t, 3, custom, 1) && v >= 0 && v <= 100000;
    DtNominalRaw(&t, 1.0f, 3, custom, 1, p);
    {
        double s = 0.0;
        for (i = 0; i < DT_CELLS; ++i) s += p[i];
        ok &= s <= 1.0 + 1e-9;
    }
    Say("a second cell is clamped so that the total stays <= 100 %", ok);
    Say("a Pistol cell is taken (v3.79 R3); a bad row / item is refused", DtSetCell(&t, 3, WtItemIndex(0x10), 100, custom, 1) == 100 && DtSetCell(&t, 3, WtItemIndex(0x34), 100, custom, 1) == 100 && DtSetCell(&t, 99, 0, 1, custom, 1) == -1 && DtSetNum(&t, 0, 7, 1, custom, 1) == -1);
    DtInit(&t);
    DtSetCell(&t, 5, 2, 1000, defs, 1);
    t.dirty = 0;
    DtClearCell(&t, 5, 2);
    ok = t.cell[5][2] == -1 && t.dirty && DtRowIsDefault(&t, 5);
    t.dirty = 0;
    DtClearCell(&t, 5, 2);
    Say("clear a cell: back to default, dirty; clearing a clear cell changes nothing", ok && !t.dirty);
    DtSetNum(&t, 5, 0, 1234, defs, 1);
    DtSetCell(&t, 5, 3, 500, defs, 1);
    DtSetNum(&t, 7, 2, 77, defs, 1);
    ok = !DtRowIsDefault(&t, 5) && !DtRowIsDefault(&t, 7) && DtCellCount(&t, 5) == 1;
    t.dirty = 0;
    DtResetRow(&t, 5);
    Say("reset a row: numbers to default and cells cleared, the other row kept", ok && DtRowIsDefault(&t, 5) && !DtRowIsDefault(&t, 7) && t.dirty);
    t.dirty = 0;
    DtResetRow(&t, 5);
    Say("resetting a default row is not a change", !t.dirty);
    DtResetAll(&t);
    Say("reset everything", DtAllDefault(&t) && t.dirty);
}
static int HasLine(const char *b, const char *text)
{
    for (; *b; b += strlen(b) + 1)
        if (!strcmp(b, text)) return 1;
    return 0;
}
static unsigned Lines(const char *b)  // lines that are not notes
{
    unsigned n = 0;
    for (; *b; b += strlen(b) + 1) n += *b != ';';
    return n;
}
static void TestSections(void)
{
    static char sT[8192], sF[40960], oT[4096], oF[4096];
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX], lenT, lenF, n;
    DtTable t, u;
    DtParseInfo info;
    int ok, i;
    ShareSets(legacy, custom);
    DtInit(&t);
    lenT = DtFormatTableSect(&t, NULL, 0, sT, sizeof sT);
    lenF = DtFormatFineSect(&t, NULL, 0, sF, sizeof sF);
    Say("an untouched table writes the 21 page rows and no ini-only row; [DropFine] writes no key", lenT > 0 && Lines(sT) == 21 && lenF > 0 && Lines(sF) == 0);
    ok = HasLine(sT, "Hummer=21.25, 3, 0.6, 0.1, 0.05") && HasLine(sT, "Cynthia=10.5, 8, 5, 1, 0.5") && HasLine(sT, "Walter=11, 8, 3.5, 1.5, 1");
    Say("the 21 keys read as the plan's section 4 shows them", ok);
    DtSetNum(&t, DTR_PATIENT, DTG_COMMON, 8000, legacy, 1);
    DtSetNum(&t, 0, DTG_COMMON, 5123, legacy, 1);
    DtSetNum(&t, 16, DTG_RARE, 100000, legacy, 1);
    DtSetCell(&t, 0, WtItemIndex(0x09), 6000, legacy, 1);
    DtSetCell(&t, 20, WtItemIndex(0x05), 2500, legacy, 1);
    DtSetCell(&t, 25, WtItemIndex(0x14), 12, legacy, 1);
    lenT = DtFormatTableSect(&t, NULL, 0, sT, sizeof sT);
    lenF = DtFormatFineSect(&t, NULL, 0, sF, sizeof sF);
    Say("an edited table writes the Patient row too and only the hand-set cells", lenT > 0 && Lines(sT) == 22 && lenF > 0 && Lines(sF) == 3);
    DtParseSections(&u, sT, lenT, sF, lenF, &info);
    ok = DtSameData(&t, &u) && !info.bad && !info.scaled && !info.badCells && !info.unknownT && !info.unknownF;
    Say("write then read gives the same table (numbers and cells), nothing flagged", ok);
    {
        static const char kT[] = "; note\0hummer = 11.45,0.5;0.05\0Jasper=60, 50, 40\0Andrew=1,2\0Foo=1\0Walter=7, 4, 1\0\0";
        static const char kF[] = "Hummer.Drink = 6\0hummer.drink=7\0Hummer.Nothing=3\0Walter.Sword=abc\0Walter.Kit=2.5\0Bar=1\0\0";
        DtParseSections(&u, kT, (unsigned)sizeof kT - 1, kF, (unsigned)sizeof kF - 1, &info);
        ok = info.bad == 1u << 18 && info.scaled == 1u << 17 && u.num[17][0] > u.num[17][1] && u.num[18][0] == DtDefaultNum(18, 0) && info.unknownT == 1 &&
             info.unknownF == 2 && info.badCells == 1 && u.cell[0][0] == 6000 && u.cell[20][WtItemIndex(0x0B)] == 2500 && u.cell[20][WtItemIndex(0x05)] == -1;
        Say("a bad row = its default (flagged), a row over 100 % scaled (flagged), unknown keys counted, the first of a repeated cell counts", ok);
        memcpy(oT, kT, sizeof kT);
        n = DtFormatTableSect(&u, oT, (unsigned)sizeof kT - 1, sT, sizeof sT);
        ok = n > 0 && HasLine(sT, "Foo=1") && !HasLine(sT, "Andrew=1,2") && HasLine(sT, "Andrew=10.5, 8, 5, 1, 0.5") ;
        memcpy(oF, kF, sizeof kF);
        n = DtFormatFineSect(&u, oF, (unsigned)sizeof kF - 1, sF, sizeof sF);
        {
            const char *q;
            int bar = 0, nothing = 0, drink = 0;
            for (q = sF; *q; q += strlen(q) + 1) bar += !strncmp(q, "Bar=1", 5), nothing += !strncmp(q, "Hummer.Nothing=3", 16), drink += !strncmp(q, "Hummer.Drink=6", 14);
            ok &= n > 0 && bar == 1 && nothing == 1 && drink == 1;
        }
        Say("a write keeps the unknown lines of the old sections and drops nothing else", ok);
    }
    DtParseSections(&u, NULL, 0, NULL, 0, &info);
    Say("a missing section = the defaults", DtAllDefault(&u) && !info.bad);
    ok = 1;
    for (i = 0; i < DT_ROWS; ++i) ok &= DtRowIsDefault(&u, i);
    Say("every row default after reading nothing", ok);
}
static void TestLogHealth(void)
{
    // DtMonsterFloor needs the store (not in this build); the rule it follows is checked on the pure numbers
    DtTable t;
    int i, ok = 1;
    DtInit(&t);
    for (i = 0; i < 9; ++i) ok &= i == 9 || t.num[i][0] + t.num[i][1] + t.num[i][2] + t.num[i][3] + t.num[i][4] == 25000u || i == 9;
    Say("every monster row of the shipped table sums to 25 % (the no-drop check's floor stays kDropRates.common)", ok);
}

// v3.79 R3 (reverses v3.78 V378-002): a [DropFine] line for the Pistol or the Torch is a cell like any other
static void TestNeverDropParse(void)
{
    static const char kF[] = "Hummer.Pistol=5\0Hummer.Torch=1\0Hummer.Drink=6\0";
    DtTable u;
    DtParseInfo info;
    int r, i, n = 0, ok, ip = -1, it = -1;
    unsigned s[WT_N_MAX];
    DtCellKey("Hummer.Pistol", &r, &ip);
    DtCellKey("Hummer.Torch", &r, &it);
    ok = ip >= 0 && it >= 0 && (kWtItems[ip].flags & WTF_NEVER_DROP) && (kWtItems[it].flags & WTF_NEVER_DROP);  // the flag stays (drops.inc's runtime rule)
    memset(s, 0, sizeof s);
    DtInit(&u);
    ok &= DtSetCell(&u, 0, ip, 5000, s, 0) == 5000;
    Say("the Pistol and the Torch keep WTF_NEVER_DROP (the runtime rule) and DtSetCell takes their cells", ok);
    DtInit(&u);
    DtParseSections(&u, NULL, 0, kF, (unsigned)sizeof kF - 1, &info);
    for (i = 0; i < DT_CELLS; ++i) n += u.cell[0][i] >= 0;
    Say("[DropFine] Pistol / Torch lines: both cells set (5 %, 1 %) with the Drink cell (6), none bad",
        u.cell[0][ip] == 5000 && u.cell[0][it] == 1000 && info.badCells == 0 && n == 3 && DtCellCount(&u, 0) == 3 && !info.unknownF);
}
// v3.82 FT: Fine Tune's Paste (droptable_sim.h DtClip / DtPasteRow / DtFamilyRows): one pure row copy, the dtstore.inc edit only wraps it in the lock
static void TestPaste(void)
{
    unsigned legacy[WT_N_MAX], custom[WT_N_MAX];
    DtTable t, before;
    DtClip c;
    int clamped = -1, fam[DT_ROWS_PAGE], n, i, r, ok;
    double p[DT_CELLS];
    ShareSets(legacy, custom);
    DtInit(&t);
    DtClipInit(&c);
    Say("nothing copied: a paste is refused (-1), the table untouched", DtPasteRow(&t, 0, &c, custom, 1, &clamped) == -1 && !t.dirty && clamped == 0);
    t.num[3][DTG_COMMON] = 6000, t.num[3][DTG_UNCOMMON] = 1000;
    t.cell[3][WtItemIndex(0x09)] = 4000, t.cell[3][2] = 250;
    DtClipTake(&c, &t, 3);
    t.dirty = 0;
    Say("pasting a row onto itself changes nothing (dirty stays 0)", DtPasteRow(&t, 3, &c, custom, 1, &clamped) == 0 && !t.dirty && clamped == 0);
    before = t;
    Say("an exact copy fits and goes in whole (the numbers and the cells equal the source)",
        DtPasteRow(&t, 12, &c, custom, 1, &clamped) == 1 && clamped == 0 && t.dirty && !memcmp(t.num[12], c.num, sizeof c.num) &&
        !memcmp(t.cell[12], c.cell, sizeof c.cell) && DtFits(&t, 12, custom, 1));
    ok = 1;
    for (r = 0; r < DT_ROWS; ++r)
        if (r != 12 && (memcmp(t.num[r], before.num[r], sizeof t.num[r]) || memcmp(t.cell[r], before.cell[r], sizeof t.cell[r]))) ok = 0;
    Say("... and no other row moves; the rarity allocation stays", ok && !memcmp(t.rar, before.rar, sizeof t.rar));
    t.cell[12][5] = 77;
    Say("a paste replaces the target's own cells (one the clip does not hold goes back to automatic)",
        DtPasteLoses(&t, 12, &c) == 1 && DtPasteRow(&t, 12, &c, custom, 1, &clamped) == 1 && t.cell[12][5] == -1);
    // the clip's cells alone, on a target whose own numbers are already high: the cells are trimmed to the 100 % room (never above it)
    {
        DtTable d;
        DtClip c2;
        DtInit(&d);
        DtClipInit(&c2);
        for (i = 0; i < DT_CELLS; ++i) c2.cell[i] = 60000;  // 34 x 60 %: never fits
        c2.src = 0;
        Say("a clip that cannot fit goes in trimmed: the row stays at or under 100 %", DtPasteRow(&d, 5, &c2, custom, 1, &clamped) == 1 && clamped > 0 &&
            DtNominalRaw(&d, 1.0f, 5, custom, 1, p) <= 1.0 + 1e-9);
        c2.src = 0;
        memset(c2.cell, 0xFF, sizeof c2.cell);  // all -1: the cells cleared, the numbers of the clip
        c2.num[0] = 9900;
        Say("... a clip with no cells clears the target's cells and sets its numbers", DtPasteRow(&d, 5, &c2, custom, 1, &clamped) == 1 &&
            DtCellCount(&d, 5) == 0 && d.num[5][0] == 9900);
    }
    // families: the same five numbers for every member of the class and nothing for the other classes or the hidden rows
    DtInit(&t);
    DtClipInit(&c);
    t.num[0][DTG_COMMON] = 20000;
    t.cell[0][0] = 1500;
    DtClipTake(&c, &t, 0);  // Hummer
    before = t;
    n = DtFamilyRows(0, fam);
    Say("the family of Hummer is the five Weak enemies", n == 5 && fam[0] == 0 && fam[1] == 1 && fam[2] == 2 && fam[3] == 7 && fam[4] == 8);
    for (i = 0; i < n; ++i) DtPasteRow(&t, fam[i], &c, custom, 1, &clamped);
    ok = 1;
    for (r = 0; r < DT_ROWS; ++r) {
        const int weak = r == 0 || r == 1 || r == 2 || r == 7 || r == 8;
        if (weak ? (memcmp(t.num[r], c.num, sizeof c.num) || memcmp(t.cell[r], c.cell, sizeof c.cell)) :
                   (memcmp(t.num[r], before.num[r], sizeof t.num[r]) || memcmp(t.cell[r], before.cell[r], sizeof t.cell[r])))
            ok = 0;
    }
    Say("a family paste fills the five Weak rows and leaves Strong / Ghost / Named / Walter / Whitestool and WallMan .. Patient alone", ok);
    Say("Walter (alone in his class) and Whitestool (no class) have no family", DtFamilyRows(DTR_WALTER, fam) == 0 && DtFamilyRows(9, fam) == 0);
    Say("the other classes: Strong 4, Ghost 6, Named 4", DtFamilyRows(3, fam) == 4 && DtFamilyRows(10, fam) == 6 && DtFamilyRows(16, fam) == 4);
    // the snapshot: the exit question's "No" puts it back whatever the paste did
    {
        DtTable snap = t;
        DtPasteRow(&t, 10, &c, custom, 1, &clamped);
        Say("a paste is a normal edit: the snapshot differs, and putting it back restores the data", !DtSameData(&t, &snap) && (t = snap, DtSameData(&t, &snap)));
    }
}

#include "hersout.h"
int main(void)
{
    const int hersOut = (HersOut(), 1);  // v3.105.0 EILEEN WPN
    memcpy(g_def, kWtDefSupply, sizeof kWtDefSupply);  // v3.85 SH
    TestPaste();
    TestDefaults();
    TestParse();
    TestRowOf();
    TestDefaultTable();
    TestEditedRow();
    TestNominal();
    TestFine();
    TestEditApi();
    TestSections();
    TestNeverDropParse();
    TestLogHealth();
    printf("\n%d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
