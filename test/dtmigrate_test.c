// v3.83 DS: native test of the drop scale (x 25/12) and the [DropTable] read rule (droptable_sim.h kDtClassNum / kDtOldClassNum /
// DtIsOldDefaultRow / DtParseSections' info.migrated). Build and run: test\build_dtmigrate_test.cmd.
// Gates: every class of the new table sums to exactly 25 000 (25 %) and is the old number x 25/12 to within one thousandth; the
// factors 0.25 / 0.5 / 1 / 2 give 6.25 / 12.5 / 25 / 50 % any item (No Drop 93.75 / 87.5 / 75 / 50 %) for every classed row; a row equal
// to its class's OLD default reads as the new default (3 or 5 numbers, any spacing, any row incl. the five ini-only rows); a hand-set row
// stays exact; a row equal to a NEW default is unchanged and not counted; a row that equals ANOTHER class's old default stays exact;
// reading twice gives the same table; the writer never writes because of the rule (a read never marks the table dirty).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/droptable_sim.h"

static int g_fail, g_n;
static void Say(const char *what, int ok)
{
    ++g_n;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}
// a [DropTable] section buffer ("k=v\0...\0\0") from lines
static unsigned Sect(char *b, size_t cap, const char *const *lines, int n)
{
    unsigned o = 0;
    int i;
    for (i = 0; i < n; ++i) {
        const size_t l = strlen(lines[i]);
        if (o + l + 2 > cap) return 0;
        memcpy(b + o, lines[i], l + 1);
        o += (unsigned)l + 1u;
    }
    b[o] = 0;
    return o;
}
static int HasLine(const char *b, unsigned len, const char *want)  // a NUL-separated section holds the line
{
    unsigned o = 0;
    while (o < len && b[o]) {
        if (!strcmp(b + o, want)) return 1;
        o += (unsigned)strlen(b + o) + 1u;
    }
    return 0;
}
static void RowLine(char *out, size_t cap, int row, const unsigned *num, int five)
{
    char x[5][24];
    int k;
    for (k = 0; k < 5; ++k) DtFormatNum(num[k], x[k], sizeof x[k]);
    if (five) sprintf_s(out, cap, "%s=%s, %s, %s, %s, %s", DtRowKey(row), x[0], x[1], x[2], x[3], x[4]);
    else sprintf_s(out, cap, "%s=%s,%s ; %s", DtRowKey(row), x[0], x[1], x[2]);  // a 3-number line with odd spacing
}
int main(void)
{
    int k, g, r, ok;
    char sT[8192];
    unsigned lenT;
    static char line[DT_ROWS][96];
    const char *ptr[DT_ROWS];
    DtTable t;
    DtParseInfo info;
    double p[DT_CELLS];
    const float mults[4] = { 0.25f, 0.5f, 1.0f, 2.0f };
    const double want[4] = { 0.0625, 0.125, 0.25, 0.5 };

    // ---- the arithmetic
    ok = 1;
    for (k = 0; k < DTK_N; ++k) {
        unsigned sn = 0, so = 0;
        for (g = 0; g < DTG_N; ++g) {
            const unsigned o = kDtOldClassNum[k][g], n = kDtClassNum[k][g];
            sn += n, so += o;
            ok &= (n * 12u + 12u >= o * 25u + 6u) && (n * 12u <= o * 25u + 18u);  // |n - o*25/12| <= 1/2 + 1 thousandth (Walter's common +1)
            ok &= !!o == !!n;
        }
        ok &= sn == 25000u && so == 12000u;
        printf("   class %d: old sum %u -> new sum %u\n", k, so, sn);
    }
    Say("every class: old sum 12 000 -> new sum 25 000, each number = old x 25/12 within one thousandth, zeros stay zero", ok);
    Say("Walter's common is 14 584 (the largest-remainder thousandth), the other classes round to nearest",
        kDtClassNum[DTK_WALTER][0] == 14584 && kDtClassNum[DTK_WEAK][0] == 23854 && kDtClassNum[DTK_WEAK][1] == 1042 && kDtClassNum[DTK_STRONG][1] == 4167);
    ok = 1;
    for (r = 0; r < DT_ROWS; ++r) {
        double any[4];
        DtInit(&t);
        for (k = 0; k < 4; ++k) any[k] = DtNominal(&t, mults[k], r, kWtDefSupply, 1, p);
        if (kDtRowClass[r] == DTK_NONE) {
            ok &= any[0] == 0.0 && any[3] == 0.0;
        } else {
            for (k = 0; k < 4; ++k) ok &= fabs(any[k] - want[k]) < 1e-6;
        }
    }
    Say("any-item chance of every classed row at x0.25 / x0.5 / x1 / x2 = 6.25 / 12.5 / 25 / 50 % (No Drop 93.75 / 87.5 / 75 / 50 %); Whitestool 0", ok);

    // ---- the read rule
    // 1. a table of OLD defaults, 3-number and 5-number lines, reads as the new defaults
    for (r = 0; r < DT_ROWS; ++r) {
        unsigned old[5] = { 0, 0, 0, 0, 0 };
        if (kDtRowClass[r] != DTK_NONE) memcpy(old, kDtOldClassNum[kDtRowClass[r]], sizeof old);
        RowLine(line[r], sizeof line[r], r, old, r & 1);
        ptr[r] = line[r];
    }
    lenT = Sect(sT, sizeof sT, ptr, DT_ROWS);
    DtParseSections(&t, sT, lenT, NULL, 0, &info);
    {
        DtTable d;
        unsigned want_bits = 0;
        DtInit(&d);
        for (r = 0; r < DT_ROWS; ++r) want_bits |= kDtRowClass[r] != DTK_NONE ? 1u << r : 0u;
        Say("all 26 rows at the OLD defaults (3 and 5 numbers) read as the new table; 25 flagged (Whitestool has no class and no old default)",
            DtSameData(&t, &d) && info.migrated == want_bits && !info.bad && !info.scaled && !t.dirty);
    }
    // 2. a hand-set row stays exact; so does a row that differs in ONE number
    {
        static const char *const L[] = { "Hummer=11.45, 0.5, 0.06", "Walter=7, 4, 1, 0.5, 0", "Cynthia=5, 4, 3", "GumHead=9.9,2,0.1", "Tremer=20, 1, 0.1" };
        lenT = Sect(sT, sizeof sT, L, 5);
        DtParseSections(&t, sT, lenT, NULL, 0, &info);
        Say("hand-set rows (one number off; a legendary number added; 5 numbers 0.5 off) stay exact; the unchanged Cynthia and GumHead read as the new default",
            t.num[DtRowFind("Hummer", 6)][2] == 60 && t.num[DtRowFind("Hummer", 6)][0] == 11450 && t.num[20][3] == 500 && t.num[20][0] == 7000 &&
                t.num[DtRowFind("Tremer", 6)][0] == 20000 && DtNumsDefault(&t, DtRowFind("Cynthia", 7)) && DtNumsDefault(&t, DtRowFind("GumHead", 7)) &&
                info.migrated == (1u << DtRowFind("Cynthia", 7) | 1u << DtRowFind("GumHead", 7)));
    }
    // 3. a row equal to a NEW default is unchanged and not counted
    {
        char a[96], b[96];
        const char *L[2];
        RowLine(a, sizeof a, DtRowFind("Hummer", 6), kDtClassNum[DTK_WEAK], 1);
        RowLine(b, sizeof b, 20, kDtClassNum[DTK_WALTER], 0);
        L[0] = a, L[1] = b;
        lenT = Sect(sT, sizeof sT, L, 2);
        DtParseSections(&t, sT, lenT, NULL, 0, &info);
        Say("rows equal to a NEW default (3 or 5 numbers) are the new default and not counted as read by the rule", info.migrated == 0 && DtNumsDefault(&t, 0) && DtNumsDefault(&t, 20));
    }
    // 4. a row that equals ANOTHER class's old default belongs to its enemy: hand-set, stays exact
    {
        static const char *const L[] = { "Hummer=9.9, 2, 0.1", "Victim01=5, 4, 3", "Walter=7.75, 4, 0.25", "Cynthia=11.45, 0.5, 0.05" };
        lenT = Sect(sT, sizeof sT, L, 4);
        DtParseSections(&t, sT, lenT, NULL, 0, &info);
        Say("a weak enemy given the strong class's old row (and Victim01 the named, Walter the ghost, Cynthia the weak) stays exact: the user chose it",
            info.migrated == 0 && t.num[DtRowFind("Hummer", 6)][0] == 9900 && t.num[DtRowFind("Victim01", 8)][0] == 5000 && t.num[20][0] == 7750 && t.num[16][0] == 11450);
    }
    // 5. the five ini-only rows and Whitestool; 0 stays 0
    {
        static const char *const L[] = { "WallMan=11.45, 0.5, 0.05", "WallMan2=9.9, 2, 0.1", "Wheelchair2=11.45, 0.5, 0.05", "Patient=7.75, 4, 0.25", "Whitestool=0, 0, 0",
                                         "Whitestool=0, 0, 0, 0, 0" };
        lenT = Sect(sT, sizeof sT, L, 5);
        DtParseSections(&t, sT, lenT, NULL, 0, &info);
        Say("the ini-only rows follow their classes (WallMan weak, WallMan2 strong, Wheelchair2 weak, Patient ghost); Whitestool stays 0 and is not counted",
            DtNumsDefault(&t, DTR_WALLMAN) && DtNumsDefault(&t, DTR_WALLMAN2) && DtNumsDefault(&t, DTR_WHEELCHAIR2) && DtNumsDefault(&t, DTR_PATIENT) &&
                t.num[DTR_WALLMAN][0] == 23854 && t.num[DTR_PATIENT][0] == 16146 && info.migrated == (1u << DTR_WALLMAN | 1u << DTR_WALLMAN2 | 1u << DTR_WHEELCHAIR2 | 1u << DTR_PATIENT));
    }
    // 6. the whole read is stable (twice = the same), and the hand-set cells of an old-default row are kept
    {
        static const char *const L[] = { "Hummer=11.45, 0.5, 0.05", "Hummer=1, 1, 1" };
        static const char F[] = "Hummer.Drink=6\0\0";
        DtTable u;
        DtParseInfo i2;
        lenT = Sect(sT, sizeof sT, L, 1);
        DtParseSections(&t, sT, lenT, F, (unsigned)sizeof F - 1, &info);
        DtParseSections(&u, sT, lenT, F, (unsigned)sizeof F - 1, &i2);
        Say("an old-default row with a hand-set [DropFine] cell reads as the new numbers and keeps its cell; reading twice gives the same table",
            DtSameData(&t, &u) && t.cell[0][0] == 6000 && t.num[0][0] == 23854 && info.migrated == 1u && i2.migrated == 1u);
    }
    // 7. the writer: a table read by the rule writes the new defaults (21 rows), and writing then reading flags nothing
    {
        char w[8192];
        unsigned wl;
        DtTable u;
        lenT = Sect(sT, sizeof sT, ptr, DT_ROWS);
        DtParseSections(&t, sT, lenT, NULL, 0, &info);
        wl = DtFormatTableSect(&t, NULL, 0, w, sizeof w);
        DtParseSections(&u, w, wl, NULL, 0, &info);
        Say("what the writer writes after the rule is the new table (Hummer=23.854, 1.042, 0.104) and reads back with nothing migrated",
            wl > 0 && HasLine(w, wl, "Hummer=23.854, 1.042, 0.104") && DtSameData(&t, &u) && info.migrated == 0);
    }
    printf("dtmigrate: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
