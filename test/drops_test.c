// SUPPLY DROPS: native test of the pure part of src\drops.inc (PLAN 9): the gauge and tiers from the exe's own stat
// numbers, the top-level identities, the hashed rolls and their rates, Rare within Normal within Abundant (v3.38 DR338; was Generous), the gun rule, the ledger
// (one drop per top-level being, the world budget), the tracker (kills only as live -> dead on consecutive ticks, by the
// player; full downs only from a standing / staggered state; restored beings and gaps never fire), the pool plan and the
// marker. Build and run: test\build_drops_test.cmd (cl /O2 x86, as build.cmd).
// v3.38 DR338: the levels are 0 Off, 1 Rare, 2 Normal, 3 Abundant (DROP_RARE / DROP_NORMAL / DROP_ABUNDANT; v3.37's 1 Normal,
// 2 Generous); TestLevels338 covers each level's chances, the equal shares with and without each gun, the ini names.
#define _CRT_SECURE_NO_WARNINGS  // (sprintf into fixed buffers of the test)
#define WT_CONST  // v3.105.0 EILEEN WPN: hersout.h (before weights_sim.h)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define DROP_PURE_ONLY
#include "../src/drops.inc"

static int g_fail;
static void Check(int ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}

// the Normal rows of the stat table 0x5B8D80 (max HP, +0x14 / +0x18 / +0x1C) and the attack table 0x63D530, as read
// from SH4Decomp/orig/sh4.exe (PLAN 3); the damage is the strongest attack the type's file emits
typedef struct { int type, variant; float hp, dmg; int tier; const char *name; } GaugeRow;
static const GaugeRow kRows[] = {
    { 0x09, 0, 50.0f, 5.0f, DRT_WEAK, "Tremer (0x5A 5, 0x59 3)" },
    { 0x03, 0, 100.0f, 5.0f, DRT_WEAK, "Hummer (0x4A 5, 0x4B 3, 0x4C 2)" },
    { 0x06, 0, 80.0f, 10.0f, DRT_WEAK, "Wheelchair v0 (0x51 10)" },
    { 0x06, 1, 100.0f, 10.0f, DRT_WEAK, "Wheelchair v1" },
    { 0x05, 0, 100.0f, 10.0f, DRT_WEAK, "Wall Man v0 (0x4D-0x50 10)" },
    { 0x0A, 0, 120.0f, 10.0f, DRT_WEAK, "Sniffer Dog (0x5B 10)" },
    { 0x0A, 1, 120.0f, 10.0f, DRT_WEAK, "Sniffer Dog v1" },
    { 0x05, 1, 240.0f, 10.0f, DRT_STRONG, "Wall Man v1 (stage 8)" },
    { 0x05, 2, 300.0f, 10.0f, DRT_STRONG, "Wall Man v2" },
    { 0x07, 0, 200.0f, 20.0f, DRT_STRONG, "Gum Head v0 (0x52-0x55 10-20)" },
    { 0x07, 1, 300.0f, 20.0f, DRT_STRONG, "Gum Head v1 (steals)" },
    { 0x08, 0, 200.0f, 15.0f, DRT_STRONG, "Twin Victim (0x56-0x58 10-15)" },
    { 0x08, 1, 350.0f, 15.0f, DRT_STRONG, "Bottom (Twin Victim v1)" },
};

static int RunKills(int level, int tier, int owned, unsigned salt, int n, int *counts)
{
    int i, drops = 0;
    memset(counts, 0, sizeof(int) * 16);
    for (i = 0; i < n; ++i) {
        const int item = DropDecide(level, tier, DropKeyKill(2 + i % 7, 0x02000000u + (unsigned)i * 7u + salt, 7, 0), owned);
        if (item) ++drops, ++counts[item & 15];
    }
    return drops;
}

// ---- v3.32 DHS332: Enemy Copies' copies drop like their type (DropKindOf, the copy keys, the copies' session ledger,
// the rates and the farming at x4, the pool reserve under a mob of copies)
static unsigned XorShift(unsigned *s)
{
    *s ^= *s << 13, *s ^= *s >> 17, *s ^= *s << 5;
    return *s;
}
static void TestCopies(void)
{
    char b[320];
    int id_, i;
    // -- which beings give what
    {
        const unsigned orig = EnmScriptId(5, 0, 3, 4), cp = EnmCopyId(3, 4, 2), cyn = 0xFFFF0002u, cynCp = EnmCopyId(7, 1, 3);
        Check(DropKindOf(7, 0, 0, orig, 5, 1, &id_) == DRK_KILL && id_ < 0, "copies: an original Gum Head of this world: a kill");
        Check(DropKindOf(7, 0, 0, cp, 5, 1, &id_) == DRK_KILL_COPY && id_ < 0, "copies: its copy: a copy kill");
        Check(DropKindOf(7, 0, 0, cp, 5, 0, &id_) == DRK_NONE, "copies: CopyDrops=0: the copy never drops (v3.31)");
        Check(DropKindOf(7, 0, 0, orig, 6, 1, &id_) == DRK_NONE, "copies: (a placement of another world: never, as v3.31)");
        Check(DropKindOf(7, 0, 0, 0u, 5, 1, &id_) == DRK_NONE, "copies: a nest spawn (id 0): never");
        Check(DropKindOf(0x0A, 0, 0, 0x60000001u, 5, 1, &id_) == DRK_NONE, "copies: the cheat table's extras (60xxxxxx): never");
        Check(DropKindOf(0x0C, 0, 0, cyn, 5, 1, &id_) == DRK_TOP && id_ == DI_CYNTHIA, "copies: Cynthia's ghost: the top level");
        Check(DropKindOf(0x0C, 0, 0, cynCp, 5, 1, &id_) == DRK_TOP_COPY && id_ == DI_CYNTHIA, "copies: her copy: the top level, as a copy");
        Check(DropKindOf(0x0C, 0, 0, cynCp, 5, 0, &id_) == DRK_NONE, "copies: CopyDrops=0: her copy never gives the top level (v3.31 EN331)");
        Check(DropKindOf(0x0D, 0, 0, EnmCopyId(9, 2, 1), 5, 1, &id_) == DRK_TOP_COPY && id_ == DI_JASPER &&
                  DropKindOf(0x0E, 0, 0, EnmCopyId(9, 3, 1), 4, 1, &id_) == DRK_TOP_COPY && id_ == DI_ANDREW &&
                  DropKindOf(0x0F, 0, 0, EnmCopyId(9, 4, 3), 5, 1, &id_) == DRK_TOP_COPY && id_ == DI_RICHARD,
              "copies: Jasper's, Andrew's and Richard's copies: the top level");
        Check(DropKindOf(0x0B, 2, 0, EnmCopyId(4, 5, 1), 5, 1, &id_) == DRK_NONE && DropKindOf(0x0C, 1, 0, EnmCopyId(4, 6, 1), 5, 1, &id_) == DRK_NONE &&
                  DropKindOf(0x0D, 1, 0, EnmCopyId(4, 7, 1), 5, 1, &id_) == DRK_NONE && DropKindOf(0x11, 0, 0, EnmCopyId(4, 8, 1), 5, 1, &id_) == DRK_NONE,
              "copies: the victims' and the Patient's copies give nothing, as their originals");
        Check(DropKindOf(0x02, 0, 0, EnmCopyId(4, 9, 1), 5, 1, &id_) == DRK_NONE, "copies: Whitestool copies give nothing, as their originals");
        Check(DropKindOf(7, 0, 0, 0x1E000010u, 5, 1, &id_) == DRK_NONE, "copies: a 0x1E id with k = 0 is no copy id: never");
        // v3.113.0: a pack's new enemy (newthings_sim.h NthEnemyId): as a placement of its kind, whatever CopyDrops says and in every world
        Check(DropKindOf(7, 0, 0, NthEnemyId(6, 1), 5, 1, &id_) == DRK_KILL && id_ < 0 && DropKindOf(0x0A, 1, 0, NthEnemyId(6, 8), 5, 0, &id_) == DRK_KILL && id_ < 0 &&
                  DropKindOf(3, 0, 0, NthEnemyId(49, 3), 2, 0, &id_) == DRK_KILL, "new things: a new enemy's death: a kill, also with CopyDrops=0");
        Check(DropKindOf(2, 0, 0, NthEnemyId(6, 1), 5, 1, &id_) == DRK_NONE, "new things: a new Whitestool gives nothing, as its kind");
        Check(DropKeyKill(5, NthEnemyId(6, 1), 7, 0) != DropKeyKill(5, NthEnemyId(6, 2), 7, 0) && DropKeyKill(5, NthEnemyId(6, 1), 7, 0) != DropKeyKill(6, NthEnemyId(6, 1), 7, 0),
              "new things: each its own roll");
    }
    // -- every copy has its own key, never its original's
    {
        int okId = 1, okKey = 1, okSib = 1, okVisit = 1, okTop = 1, stage, room, n, k, half;
        for (stage = 2; stage <= 8; ++stage)
            for (half = 0; half < 2; ++half)
                for (room = 1; room < 43; ++room)
                    for (n = 0; n < 31; ++n) {
                        const unsigned orig = EnmScriptId(stage, half, room, n);
                        unsigned ks[4];
                        ks[0] = DropKeyKill(stage, orig, 7, 0);
                        for (k = 1; k <= 3; ++k) {
                            const unsigned cid = DropCopyKillId(EnmCopyId(room, n, k), half);
                            const unsigned st = cid >> 24 & 0x7F;
                            if (st >= 2 && st <= 8) okId = 0;  // a copy's identity can never be a placement's
                            if (cid == orig) okId = 0;
                            ks[k] = DropKeyKill(stage, cid, 7, 0);
                            if (ks[k] == ks[0]) okKey = 0;
                            if (DropCopyKillId(EnmCopyId(room, n, k), half) == DropCopyKillId(EnmCopyId(room, n, k), !half)) okVisit = 0;
                        }
                        if (ks[1] == ks[2] || ks[1] == ks[3] || ks[2] == ks[3]) okSib = 0;
                    }
        for (i = 0; i < 64; ++i) {
            const unsigned c1 = EnmCopyId(7, 1, 1 + i % 3);
            if (DropKeyTopCopy(DI_CYNTHIA, 5, 0, c1, i) == DropKeyTop(DI_CYNTHIA, 5, 0, i)) okTop = 0;
            if (DropKeyTopCopy(DI_CYNTHIA, 5, 0, c1, i) == DropKeyTopCopy(DI_CYNTHIA, 5, 0, c1, i + 1)) okTop = 0;
            if (DropKeyTopCopy(DI_CYNTHIA, 5, 0, EnmCopyId(7, 1, 1), i) == DropKeyTopCopy(DI_CYNTHIA, 5, 0, EnmCopyId(7, 1, 2), i)) okTop = 0;
            if (DropKeyTopCopy(DI_CYNTHIA, 5, 0, c1, i) == DropKeyTopCopy(DI_CYNTHIA, 5, 1, c1, i)) okTop = 0;
        }
        Check(okId, "copies: a copy's identity (copy id + visit bit) is never a placement id of any world (stage bits 0x1E)");
        Check(okKey, "copies: no copy's kill key equals its original's (7 worlds x 2 visits x 42 rooms x 31 objects x 3 copies)");
        Check(okSib && okVisit, "copies: the three copies of one original have three keys; the second visit gives other keys");
        Check(okTop, "copies: a copy's full down key: never the original's, new for every down, per copy and per visit");
    }
    // -- the copies' ledger: session only, the level's budget x the copies per original, top level unlimited
    {
        DropCopyLedger c;
        DropLedger L;
        int per, lvl, given, okBudget = 1, j;
        memset(&L, 0, sizeof L);
        for (lvl = DROP_VRARE; lvl <= DROP_ABUNDANT; ++lvl)  // v3.38 DR338: + Rare
            for (per = 1; per <= 3; ++per) {
                memset(&c, 0, sizeof c);
                DropCopyLedgerReset(&c);
                for (given = 0, j = 0; j < 200; ++j)
                    if (DropCopyAllowed(&c, lvl, DRT_WEAK, 4, 0, per)) DropCopyCommit(&c, DRT_WEAK), ++given;
                if (given != kDropRates[lvl].worldBudget * per) okBudget = 0;
            }
        sprintf(b, "copies: the copies' budget a world visit = the level's x copies per original (Rare 4 / 8 / 12, Normal 8 / 16 / 24, Abundant 15 / 30 / 45 at x2 / x3 / x4)");
        Check(okBudget, b);
        Check(DropCopyBudget(DROP_NORMAL, 0) == 8 && DropCopyBudget(DROP_NORMAL, 9) == 24 && DropCopyBudget(0, 3) == 0, "copies: per clamped to 1..3; Off: none");
        memset(&c, 0, sizeof c);
        for (j = 0; j < 24; ++j) DropCopyAllowed(&c, DROP_NORMAL, DRT_WEAK, 4, 0, 3), DropCopyCommit(&c, DRT_WEAK);
        Check(!DropCopyAllowed(&c, DROP_NORMAL, DRT_STRONG, 4, 0, 3), "copies: x4, Normal: the 25th copy drop of a world visit is refused");
        Check(DropCopyAllowed(&c, DROP_NORMAL, DRT_TOP, 4, 0, 3), "copies: the top level has no budget (as the originals)");
        Check(DropCopyAllowed(&c, DROP_NORMAL, DRT_WEAK, 4, 1, 3), "copies: the second visit of the world starts afresh (copies come back then)");
        for (j = 0; j < 24; ++j) DropCopyCommit(&c, DRT_WEAK);
        Check(DropCopyAllowed(&c, DROP_NORMAL, DRT_WEAK, 5, 1, 3), "copies: another world starts afresh");
        for (j = 0; j < 24; ++j) DropCopyCommit(&c, DRT_WEAK);
        c.downs = 7;
        DropCopyLedgerReset(&c);
        Check(DropCopyAllowed(&c, DROP_NORMAL, DRT_WEAK, 5, 1, 3) && c.downs == 7, "copies: a load / world reset starts the budget afresh; the down count keeps growing");
        Check(!DropCopyAllowed(&c, 0, DRT_WEAK, 5, 1, 3) && !DropCopyAllowed(&c, DROP_NORMAL, DRT_WEAK, 9, 1, 3), "copies: Off or outside the worlds: never");
        {
            static const unsigned char zero[8] = { 0 };
            Check(!memcmp(L.b, zero, 8), "copies: the saved ledger is never touched by a copy (only DropCopyLedger moves)");
        }
    }
    // -- the rates: a copy rolls exactly like its original (per kill / per down), and the farming at x4
    {
        static const int kTier[2] = { DRT_WEAK, DRT_STRONG };
        unsigned rs = 0x9E3779B9u;
        int lvl, ti;
        for (lvl = DROP_VRARE; lvl <= DROP_ABUNDANT; ++lvl) {  // v3.38 DR338: + Rare
            for (ti = 0; ti < 2; ++ti) {
                const int N = 60000;
                int dO = 0, dC = 0, uO = 0, uC = 0;
                for (i = 0; i < N; ++i) {
                    const unsigned seed = XorShift(&rs) | 1u, orig = EnmScriptId(2 + i % 7, i & 1, 1 + i % 40, i % 31);
                    const unsigned cid = DropCopyKillId(EnmCopyId(1 + i % 40, i % 31, 1 + i % 3), i & 1);
                    const int io = DropDecide(lvl, kTier[ti], DropRollKey(DropKeyKill(2 + i % 7, orig, 7, 0), seed), 3);
                    const int ic = DropDecide(lvl, kTier[ti], DropRollKey(DropKeyKill(2 + i % 7, cid, 7, 0), seed), 3);
                    dO += io != 0, dC += ic != 0;
                    uO += io == 0x0B || io == 0x04, uC += ic == 0x0B || ic == 0x04;  // v3.38 DR338b: Silver Bullets are rare now
                }
                {
                    // v3.38 DR338c: one roll by class: any item r + u + c, uncommon u
                    const int cls = kTier[ti] == DRT_STRONG ? DRC_STRONG : DRC_WEAK;
                    const float pU = DropClassChanceV64(lvl, cls, DRG_UNCOMMON), pAny = DropClassAny(lvl, cls);
                    const float fo = (float)dO / N, fc = (float)dC / N;
                    sprintf(b, "copies: %s %s: a copy's drop rate %.3f = its original's %.3f (expected %.3f; uncommon %.3f / %.3f)",
                            kDropLevelName[lvl], kDropTierName[kTier[ti]], fc, fo, pAny, (float)uC / N, (float)uO / N);
                    Check(fabsf(fc - pAny) < 0.008f && fabsf(fo - pAny) < 0.008f && fabsf((float)uC / N - pU) < 0.006f, b);
                    printf("      x4 farming, %s %s: each placement gives %.2f drops per kill round (x1: %.2f)\n",
                           kDropLevelName[lvl], kDropTierName[kTier[ti]], 4.0f * pAny, pAny);
                }
            }
            {   // a named ghost's full downs: the original and three copies
                const int N = 60000;
                int rO = 0, rC = 0;
                for (i = 0; i < N; ++i) {
                    const unsigned seed = XorShift(&rs) | 1u;
                    rO += DropDecide(lvl, DRT_TOP, DropRollKey(DropKeyTop(DI_CYNTHIA, 5, i & 1, i), seed), 3) != 0;
                    rC += DropDecide(lvl, DRT_TOP, DropRollKey(DropKeyTopCopy(DI_CYNTHIA, 5, i & 1, EnmCopyId(7, 1, 1 + i % 3), i), seed), 3) != 0;
                }
                const float pN = DropClassAny(lvl, DRC_NAMED);  // v3.38 DR338c: the named ghost class (copies roll like it)
                sprintf(b, "copies: %s: a copy's full down gives an item %.3f of the time, the original %.3f (expected %.2f, the named ghost "
                           "class); x4 = %.2f items per round of four full downs (x1: %.2f)", kDropLevelName[lvl],
                        (float)rC / N, (float)rO / N, pN, 4.0f * pN, pN);
                Check(fabsf((float)rC / N - pN) < 0.008f && fabsf((float)rO / N - pN) < 0.008f, b);
            }
        }
    }
    // -- a mob of copies cannot fill the pickup pool: at least 16 of 32 stay free, 3 a room, 6 / 8 lying in all
    {
        int lvl, game, room;
        for (lvl = DROP_VRARE; lvl <= DROP_ABUNDANT; ++lvl)  // v3.38 DR338: + Rare (the same caps)
            for (game = 0; game <= 16; game += 4) {
                DropRecView v[DROP_REC_MAX];  // v3.37 MN337: DROP_REC_N is the test pool size now
                int j, rc, freeN, ours, minFree = 32, maxRoom = 0, given = 0, r2;
                memset(v, 0, sizeof v);
                for (j = 0; j < game; ++j) v[j].state = 1, v[j].active = 1;  // the game's own records (Swords, returns)
                for (room = 1; room <= 10; ++room)
                    for (j = 0; j < 12; ++j) {  // 12 copy kills a room, all dropping
                        const unsigned key = 0xC0000000u | (unsigned)room << 8 | (unsigned)j;
                        if (!DropPoolPlan(v, 5, room, lvl, key, &rc)) continue;
                        if (rc >= 0) v[rc].state = 0, v[rc].active = 0, v[rc].ours = 0;
                        for (r2 = 0; r2 < DROP_REC_N && v[r2].state; ++r2) {}
                        if (r2 == DROP_REC_N) break;
                        v[r2].state = 1, v[r2].active = 1, v[r2].ours = 1, v[r2].stage = 5, v[r2].room = room, v[r2].tier = DRT_WEAK;
                        v[r2].key = key, v[r2].seq = ++given;
                        for (freeN = 0, ours = 0, rc = 0; rc < DROP_REC_N; ++rc) {
                            freeN += !v[rc].state;
                            ours += v[rc].ours && v[rc].stage == 5 && v[rc].room == room;
                        }
                        if (freeN < minFree) minFree = freeN;
                        if (ours > maxRoom) maxRoom = ours;
                    }
                sprintf(b, "copies: %s, %d game records, 120 copy kills in 10 rooms all dropping: %d drops given, never fewer than %d "
                           "free records (>= 16), at most %d of ours in one room", kDropLevelName[lvl], game, given,
                        minFree, maxRoom);
                Check((given == 0 || minFree >= 16) && maxRoom <= kDropRates[lvl].roomCap, b);  // v3.35 GH335: 4 a room
            }
    }
}

// v3.33 EN333: lives (a revived monster rolls anew), the ledger check, the logged chance, the kill without credit
static void TestLives(void)
{
    static DropLives L;
    const unsigned k = DropKeyKill(2, 0x02040001u, 0x0A, 0), seed = 0x0A23E80Cu;
    int lives[6], i, okLife = 1, distinct = 1, j;
    unsigned keys[6];
    char b_lives[256];
    DropLivesReset(&L);
    for (i = 0; i < 6; ++i) lives[i] = DropLifeNext(&L, k), keys[i] = DropLifeKey(k, lives[i]);
    for (i = 0; i < 6; ++i) okLife &= lives[i] == i;
    for (i = 0; i < 6; ++i)
        for (j = i + 1; j < 6; ++j) distinct &= keys[i] != keys[j];
    Check(okLife && keys[0] == k && distinct, "lives: the 2:4 Sniffer revived 5 times: lives 0..5, life 0 keeps the v3.29 key, every life its own key");
    {   // the user's save 02: with one key per placement every revived death repeated the first roll; now about 1 in 4
        int n = 0, any = 0;
        for (i = 0; i < 4000; ++i) {
            const unsigned kk = DropKeyKill(2, 0x02040001u + (unsigned)(i % 7), 0x0A, 0);
            DropLives M;
            int l, wins = 0;
            DropLivesReset(&M);
            for (l = 0; l < 4; ++l) wins += DropDecide(DROP_ABUNDANT, DRT_WEAK, DropRollKey(DropLifeKey(kk, DropLifeNext(&M, kk)), seed + (unsigned)i), 3) != 0;
            n += wins, any += wins > 0;
        }
        sprintf(b_lives, "lives: Abundant, a weak monster killed 4 times a session: %.3f drops a death (0.5 expected), %.2f of the sessions see one (0.9375 expected)",
                n / 16000.0, any / 4000.0);
        Check(fabs(n / 16000.0 - 0.5) < 0.03 && fabs(any / 4000.0 - 0.9375) < 0.03, b_lives);  // v3.38 DR338c: 24 %
    }
    DropLivesReset(&L);
    Check(DropLifeNext(&L, k) == 0, "lives: a load / world reset counts from 0 again (a drop lying from before the reload still blocks its twin)");
    {   // v3.33 REV333-DROP-001: the table full: nothing is evicted; an identity not in it never gets life 0 (no repeat)
        int okFull = 1, l1, l2;
        DropLivesReset(&L);
        for (i = 0; i < DROP_LIFE_N; ++i) okFull &= DropLifeNext(&L, 0x1000u + (unsigned)i) == 0;
        okFull &= L.n == DROP_LIFE_N;
        okFull &= DropLifeNext(&L, 0x1000u) == 1;  /* the first one is still known: its second life */
        l1 = DropLifeNext(&L, 0x9000u);            /* new after the table filled */
        l2 = DropLifeNext(&L, 0x9000u);            /* the same monster again */
        okFull &= l1 >= DROP_LIFE_N && l2 >= DROP_LIFE_N && l1 != l2 && L.spilled == 2;
        okFull &= DropLifeKey(0x9000u, l1) != 0x9000u && DropLifeKey(0x9000u, l1) != DropLifeKey(0x9000u, l2);
        Check(okFull, "lives: 258 monsters killed since the load: the table keeps 256, a later monster gets a fresh key every death (never its first roll again)");
    }
    {
        DropLedger led;
        memset(&led, 0, sizeof led);
        led.b[1] = 0x04;  // bank 2 save 03: world 2 first visit 4 drops
        Check(DropLedgerSecondVisitBad(&led, 0) == 0 && DropLedgerSecondVisitBad(&led, 1) == 0, "ledger check: first-visit counts are fine");
        led.b[4] = 0x20;
        Check(DropLedgerSecondVisitBad(&led, 0) == (1 << 5) && DropLedgerSecondVisitBad(&led, 1) == 0,
              "ledger check: a second-visit count in a first-half save is flagged (world 5)");
    }
    Check(fabs(DropChance(DROP_ABUNDANT, DRT_WEAK, 0) - 0.425f) < 1e-6 && fabs(DropChance(DROP_NORMAL, DRT_STRONG, 1) - 0.06f) < 1e-6 &&
              fabs(DropChance(DROP_ABUNDANT, DRT_TOP, 2) - 0.1f) < 1e-6 && DropChance(0, DRT_WEAK, 0) == 0.0f &&
              fabs(DropChance(DROP_RARE, DRT_GHOST, 1) - 0.04f) < 1e-6 && DropChance(DROP_LEVELS, DRT_WEAK, 0) == 0.0f,
          "chance: the logged chances are the class table's (v3.84 RC: Abundant weak common 42.5 %, Normal strong uncommon 6 %, "
          "Abundant named ghost rare 10 %, Rare ghost uncommon 4 %; Off / a 5th level 0)");
    {   // a death without the player's credit: no roll, said once
        static DropTable t;
        DropTrack *e;
        int other = 0, ev, ev2, other2 = 0;
        DropTableReset(&t);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
        DropObserve2(&t, e, 1, 50.0f, 0x45, 0, &other);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
        ev = DropObserve2(&t, e, 0x0B, 0.0f, 0x5B, 0, &other);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
        ev2 = DropObserve2(&t, e, 0x0B, 0.0f, 0x5B, 0, &other2);
        Check(ev == DRE_NONE && other == 1 && ev2 == DRE_NONE && other2 == 0, "credit: a dog killed by attack 5B (a monster's) gives no roll and is said once");
        DropTableReset(&t);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 7u);
        DropObserve2(&t, e, 1, 50.0f, 0x45, 0, &other);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 7u);
        ev = DropObserve2(&t, e, 0x0B, 0.0f, 0x45, 0, &other);
        Check(ev == DRE_KILL && other == 0, "credit: the same death by Echo's attack 45 rolls (DropObserve2 = DropObserve)");
    }
}

// ---- v3.35 GH335: ghosts drop, anyone's kills roll, drops fade after 2 minutes (no world budget)
static void TestGhosts335(void)
{
    char b[320];
    int i, id;
    // -- which beings roll the ghost chance
    Check(DropKindOf2(0x0B, 3, 0, 0xFFFF0007u, 2, 1, 1, &id) == DRK_GHOST && id < 0 &&
              DropKindOf2(0x0C, 1, 0, 0xFFFF0011u, 6, 1, 1, &id) == DRK_GHOST && DropKindOf2(0x0D, 1, 0, 0xFFFF0012u, 3, 1, 1, &id) == DRK_GHOST,
          "ghosts: the victims' ghosts (0B any, 0C v1, 0D v1, FFFF00nn ids) roll on their downs");
    Check(DropKindOf2(0x11, 0, 0, 0x05040003u, 5, 1, 1, &id) == DRK_GHOST && DropKindOf2(0x11, 0, 0, 0x05040003u, 4, 1, 1, &id) == DRK_NONE,
          "ghosts: the Patient (11) with a placement id of this world rolls; another world's id never");
    Check(DropKindOf2(0x0B, 0, 0, EnmCopyId(9, 2, 1), 2, 1, 1, &id) == DRK_GHOST_COPY && DropKindOf2(0x0B, 0, 0, EnmCopyId(9, 2, 1), 2, 0, 1, &id) == DRK_NONE,
          "ghosts: a victim's copy rolls too (CopyDrops=0: never)");
    Check(DropKindOf2(0x0C, 0, 0, 0xFFFF0002u, 2, 1, 1, &id) == DRK_TOP && id == DI_CYNTHIA &&
              DropKindOf2(0x0E, 0, 0, 0xFFFF0004u, 4, 1, 1, &id) == DRK_TOP && id == DI_ANDREW,
          "ghosts: the named ghosts stay top level (their rare roll first)");
    Check(DropKindOf2(0x0B, 0, 0, 0xFFFF0007u, 2, 1, 0, &id) == DRK_NONE && DropKindOf2(0x0B, 0, 0, 0x60000001u, 2, 1, 1, &id) == DRK_NONE &&
              DropKindOf2(0x0B, 0, 0, 0u, 2, 1, 1, &id) == DRK_NONE && DropKindOf2(0x0A, 0, 0, 0x02020001u, 2, 1, 1, &id) == DRK_KILL,
          "ghosts: GhostDrops=0 never; the cheat table's extras and nest spawns never; monsters as before");
    // -- v3.38 DR338c: the ghost class: c 7.75 / u 4 / r 0.25 % on Normal, 12 % in all, the same on every down (no falloff)
    Check(fabsf(DropGhostChance(DROP_NORMAL, 0) - 0.25f) < 1e-6f && DropGhostChance(DROP_NORMAL, 1) == DropGhostChance(DROP_NORMAL, 0) &&
              DropGhostChance(DROP_NORMAL, 7) == DropGhostChance(DROP_NORMAL, 0) && fabsf(DropGhostChance(DROP_RARE, 3) - 0.125f) < 1e-6f &&
              fabsf(DropGhostChance(DROP_ABUNDANT, 2) - 0.5f) < 1e-6f,
          "ghosts: every down rolls the full ghost chance (Rare 12.5 %, Normal 25 %, Abundant 50 %; v3.83 DS x 25/12; no halving since v3.38 DR338c)");
    {
        static const struct { int level, down; double rate; } kR[] = {  // v3.38 DR338: + Rare; Generous = Abundant
            { DROP_NORMAL, 0, 0.25 }, { DROP_NORMAL, 1, 0.25 }, { DROP_NORMAL, 2, 0.25 }, { DROP_NORMAL, 9, 0.25 },  // v3.38 DR338c: no falloff
            { DROP_ABUNDANT, 0, 0.5 }, { DROP_ABUNDANT, 1, 0.5 }, { DROP_ABUNDANT, 2, 0.5 },
            { DROP_RARE, 0, 0.125 }, { DROP_RARE, 1, 0.125 }, { DROP_RARE, 2, 0.125 } };
        int k, counts[16], mono = 1;
        for (k = 0; k < (int)(sizeof kR / sizeof kR[0]); ++k) {
            const int n = 200000;
            int d = 0, other = 0;
            memset(counts, 0, sizeof counts);
            for (i = 0; i < n; ++i) {
                const int it = DropDecideGhost(kR[k].level, kR[k].down, DropRollKey(DropKeyKill(2, 0xFFFF0000u + (unsigned)i, 0x0B, 0), 0x5EEDu + (unsigned)k), 3);
                if (it) ++d, ++counts[it & 15];
                other += it == 0x06;  // v3.38 DR338b: any group now (common 70 / uncommon 20 / rare 10 %); never a non-drop item
            }
            sprintf(b, "ghosts: %s, down %d of a ghost this world visit: %.2f %% drop (expected %.2f %%)",
                    kDropLevelName[kR[k].level], kR[k].down + 1, 100.0 * d / n, 100.0 * kR[k].rate);
            Check(fabs((double)d / n - kR[k].rate) < 0.004 && !other, b);
        }
        for (i = 0; i < 100000; ++i) {
            const unsigned key = DropKeyKill(3, 0xFFFF0100u + (unsigned)i, 0x0B, 1);
            int dn;
            for (dn = 0; dn < 3; ++dn)
                mono &= (!DropDecideGhost(DROP_NORMAL, dn, key, 3) || DropDecideGhost(DROP_ABUNDANT, dn, key, 3)) &&
                        (!DropDecideGhost(DROP_RARE, dn, key, 3) || DropDecideGhost(DROP_NORMAL, dn, key, 3));  // v3.38 DR338
            mono &= DropDecideGhost(DROP_NORMAL, 1, key, 3) == DropDecideGhost(DROP_NORMAL, 0, key, 3);  // v3.38 DR338c: no falloff
        }
        Check(mono, "ghosts: every Rare ghost drop is a Normal one, every Normal one an Abundant one; a later down rolls as the first");
        Check(DropDecideGhost(0, 0, 123u, 3) == 0 && DropGhostChance(0, 0) == 0.0f, "ghosts: Off never");
    }
    {   // the downs of one ghost, counted per world visit
        static DropGhostDowns g;
        int okSeq = 1, k;
        DropGhostDownsReset(&g);
        for (k = 0; k < 5; ++k) okSeq &= DropGhostDownNext(&g, 2, 0, 0xFFFF0007u) == k;
        okSeq &= DropGhostDownNext(&g, 2, 0, 0xFFFF0008u) == 0;           // another ghost: its own count
        okSeq &= DropGhostDownNext(&g, 2, 0, EnmCopyId(9, 2, 1)) == 0;    // its copy: its own count
        Check(okSeq, "ghosts: a ghost's downs count 1, 2, 3 ... in a world visit (each ghost and each copy on its own)");
        Check(DropGhostDownNext(&g, 2, 1, 0xFFFF0007u) == 0 && DropGhostDownNext(&g, 3, 1, 0xFFFF0007u) == 0,
              "ghosts: the second visit and another world start afresh");
        DropGhostDownsReset(&g);
        Check(DropGhostDownNext(&g, 3, 1, 0xFFFF0007u) == 0, "ghosts: a load / world reset starts afresh");
        for (k = 0; k < DROP_GHOST_N; ++k) DropGhostDownNext(&g, 4, 0, 0x1000u + (unsigned)k);
        Check(DropGhostDownNext(&g, 4, 0, 0x9999u) == 2 && g.spill == 1, "ghosts: 64 ghosts downed: a 65th is counted as a 3rd down (the log only: no falloff since v3.38 DR338c)");
        Check(DropGhostBeingKey(0, DI_JASPER, 0xFFFF0003u) == (0x70000000u | DI_JASPER) && DropGhostBeingKey(1, DI_JASPER, 0x1E001C05u) == 0x1E001C05u &&
                  DropGhostBeingKey(0, -1, 0xFFFF0007u) == 0xFFFF0007u, "ghosts: a named ghost counts by its identity, a copy by its id");
        Check(DropTopIsGhost(DI_CYNTHIA) && DropTopIsGhost(DI_RICHARD) && !DropTopIsGhost(DI_WALTER) && !DropTopIsGhost(-1),
              "ghosts: Walter (the stalker) is not a ghost (his own class, v3.38 DR338c)");
    }
    {   // v3.38 DR338c: a named ghost: one roll of its class (5 / 4 / 3 % on Normal), no second roll
        const int n = 200000;
        int d = 0, rare = 0;
        for (i = 0; i < n; ++i) {
            const unsigned key = DropRollKey(DropKeyTop(DI_CYNTHIA, 5, 1, i), 0xABCDu);
            const int it = DropDecide(DROP_NORMAL, DRT_TOP, key, 3);
            rare += it != 0 && DropGroupOf(it) == DRG_RARE;
            d += it != 0;
        }
        sprintf(b, "ghosts: Cynthia's down at Normal: %.2f %% rare, %.2f %% any (expected 6.25 %% and 25 %%)", 100.0 * rare / n, 100.0 * d / n);
        Check(fabs((double)rare / n - 0.0625) < 0.003 && fabs((double)d / n - 0.25) < 0.006, b);
    }
    Check(DropTierRank(DRT_GHOST) == DropTierRank(DRT_WEAK) && DropTierRank(DRT_STRONG) > DropTierRank(DRT_GHOST) &&
              !strcmp(kDropTierName[DRT_GHOST], "ghost"), "ghosts: a ghost's drop ranks as a weak one (named 'ghost')");
    {   // one roll per down: a re-down / stumble inside the same down never rolls again
        static DropTable t;
        DropTrack *e;
        static const struct { int cls; float hp; } kSeq[] = { { 1, 300.0f }, { 0x0A, 120.0f }, { 0x0A, 0.0f }, { 0x0A, 0.0f }, { 9, 0.0f },
                                                              { 0x0A, 0.0f }, { 8, 40.0f }, { 1, 150.0f }, { 0x0A, 0.0f } };
        int ev[9], k;
        DropTableReset(&t);
        for (k = 0; k < 9; ++k) {
            ++t.tick;
            e = DropTrackGet(&t, (void *)5, (void *)6, 0xFFFF0007u);
            ev[k] = DropObserve3(&t, e, kSeq[k].cls, kSeq[k].hp, 0x10, 1, 1, NULL);
        }
        Check(ev[0] == DRE_NONE && ev[1] == DRE_NONE && ev[2] == DRE_DOWN && ev[3] == DRE_NONE && ev[4] == DRE_NONE &&
                  ev[5] == DRE_NONE && ev[6] == DRE_NONE && ev[7] == DRE_NONE && ev[8] == DRE_DOWN,
              "ghosts: a stumble (HP > 0) does not roll; the down at HP 0 rolls once; hits while it lies never; up and down again: a new roll");
    }
    // -- anyone's kills
    {
        static DropTable t;
        DropTrack *e;
        int other = 0, ev, k;
        static const int kBy[] = { 0x05, 0x40, 0x45, 0x5B, 0, -1 };
        for (k = 0; k < 6; ++k) {
            DropTableReset(&t);
            ++t.tick;
            e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
            DropObserve3(&t, e, 1, 50.0f, kBy[k], 0, 1, &other);
            ++t.tick;
            e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
            ev = DropObserve3(&t, e, 0x0B, 0.0f, kBy[k], 0, 1, &other);
            sprintf(b, "anyone: a dog killed with attack %02X (%s) rolls once (said as not yours: %d)", kBy[k] & 0xFF, DropCreditName(kBy[k]), other);
            Check(ev == DRE_KILL && other == !DropPlayerAttack(kBy[k]), b);
            ++t.tick;
            e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
            Check(DropObserve3(&t, e, 0x0B, 0.0f, kBy[k], 0, 1, &other) == DRE_NONE, "anyone: the body lying on: no second roll");
        }
        DropTableReset(&t);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 7u);
        Check(DropObserve3(&t, e, 0x0B, 0.0f, 0x5B, 0, 1, &other) == DRE_NONE, "anyone: a dead record restored (first seen dead) never rolls");
        ++t.tick;
        e = DropTrackGet(&t, (void *)3, (void *)4, 8u);
        DropObserve3(&t, e, 1, 50.0f, 0x5B, 0, 1, &other);
        ++t.tick;
        e = DropTrackGet(&t, (void *)3, (void *)4, 8u);
        Check(DropObserve3(&t, e, 0x10, 50.0f, 0x5B, 0, 1, &other) == DRE_NONE, "anyone: a scripted / story class (>= 0x10) never rolls");
        ++t.tick;
        e = DropTrackGet(&t, (void *)9, (void *)9, 9u);
        DropObserve3(&t, e, 1, 50.0f, 0x5B, 0, 1, &other);
        t.tick += 2;  // a gap (a menu, an event, a room change: the tracker resets or the tick is not consecutive)
        e = DropTrackGet(&t, (void *)9, (void *)9, 9u);
        Check(DropObserve3(&t, e, 0x0B, 0.0f, 0x5B, 0, 1, &other) == DRE_NONE, "anyone: a death across a gap (not gameplay ticks) never rolls");
        DropTableReset(&t);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
        DropObserve3(&t, e, 1, 50.0f, 0x5B, 0, 0, &other);
        ++t.tick;
        e = DropTrackGet(&t, (void *)1, (void *)2, 0x02020002u);
        Check(DropObserve3(&t, e, 0x0B, 0.0f, 0x5B, 0, 0, &other) == DRE_NONE && other == 1, "anyone: AnyKills=0 = v3.34 (the player only)");
    }
    // -- the drops' age: 120 s of gameplay, at any frame rate; pauses do not count; the record keeps it
    {
        static const int kHz[4] = { 30, 60, 120, 180 };
        int h, ok = 1, okPause = 1, okBlink = 1;
        for (h = 0; h < 4; ++h) {
            unsigned us = DropAgeUs(0u);  // a fresh drop (no tag yet)
            int tick, at = -1, off = 0, beats = 0, last = 0;
            for (tick = 0; tick < kHz[h] * 200 && at < 0; ++tick) {
                const int playing = !(tick >= kHz[h] * 30 && tick < kHz[h] * 50);  // a 20 s pause / menu at 30 s
                const unsigned before = us;
                us = DropAgeWord(DropAgeStep(us, playing, kHz[h]), 0) & DROP_AGE_US;  // through the record's word (a save)
                if (!playing) okPause &= us == before;
                if (DropAgeExpired(us)) at = tick;
                if (DropAgeBlinkOff(us)) ++off;
                if (DropAgeBlinkOff(us) != last) beats += !last, last = DropAgeBlinkOff(us);
                if (us < 105000000u) okBlink &= !DropAgeBlinkOff(us);
            }
            sprintf(b, "age: at %d Hz a drop fades at %.3f s of play + 20 s paused (expected 140, within a tick); it blinked %d times, "
                       "off %.1f of its last 15 s", kHz[h], (double)at / kHz[h], beats, (double)off / kHz[h]);
            ok = fabs((double)at / kHz[h] - 140.0) <= 1.5 / kHz[h] + 0.01 && beats >= 39 && beats <= 41 && fabs((double)off / kHz[h] - 6.0) < 0.2;
            Check(ok && okPause && okBlink, b);
        }
        Check(DropAgeUs(0u) == 0 && DropAgeUs(0x00001234u) == 0 && DropAgeUs(0x80000000u | 5000000u) == 0,
              "age: a record without our tag (a v3.34 drop, an old save, a Sword record's owner word) starts a fresh 2 minutes");
        Check(DropAgeUs(DropAgeWord(61000000u, 1)) == 61000000u && DropAgeTagged(DropAgeWord(61000000u, 1)) &&
                  (DropAgeWord(61000000u, 1) & DROP_AGE_OFF) && !(DropAgeWord(61000000u, 0) & DROP_AGE_OFF),
              "age: the word in the record (+0x70) keeps 61 s through a save and a load; the blink's off bit apart");
        Check(DropAgeStep(DropAgeStep(0, 1, 0), 1, 999) == 0 && DropAgeStep(130000000u, 1, 60) == 121000000u && !DropAgeBlinkOff(120000000u),
              "age: a junk rate does not age; the age stops at 121 s (a drop the player stands on waits); no blink once expired");
    }
}

// v3.37 MN337: the caps 64 anywhere / 10 a room with the moved pool (128 records), the stock pool's limit (32 records:
// the 16 free keep ours at 16), farming at the caps (a pickup / fade frees a place at once) and the 12-bit drop number
// renumbered before it wraps
static void TestCaps337(void)
{
    static DropRecView v[DROP_REC_MAX];
    char b[256];
    int lvl, game, recycle, j, k, rc;
    for (lvl = DROP_VRARE; lvl <= DROP_ABUNDANT; ++lvl)  // v3.38 DR338: + Rare (the same caps)
        for (game = 0; game <= 32; game += 16) {  // the game's own records: none, 16, 32 (the worst seen)
            int given = 0, maxRoom = 0, maxOurs = 0, minFree = 999, ours, freeN, here[32];
            g_dropPureRecN = 128;
            memset(v, 0, sizeof v);
            memset(here, 0, sizeof here);
            for (j = 0; j < game; ++j) v[j].state = 1, v[j].active = 1;
            for (k = 0; k < 3000; ++k) {  // kills in 30 rooms (15 in a row in each), every one dropping: no pickups, no fades
                const int rm = (k / 15) % 30;
                int r2;
                if (!DropPoolPlan(v, 4, rm, lvl, 0x40000000u + (unsigned)k, &recycle)) continue;
                if (recycle >= 0) --here[v[recycle].room], v[recycle].state = 0, v[recycle].active = 0, v[recycle].ours = 0;
                for (r2 = 0; r2 < DROP_REC_N && v[r2].state; ++r2) {}
                if (r2 == DROP_REC_N) break;
                v[r2].state = 1, v[r2].active = 1, v[r2].ours = 1, v[r2].stage = 4, v[r2].room = rm, v[r2].tier = DRT_WEAK;
                v[r2].key = 0x40000000u + (unsigned)k, v[r2].seq = ++given;
                if (++here[rm] > maxRoom) maxRoom = here[rm];
                for (ours = 0, freeN = 0, rc = 0; rc < DROP_REC_N; ++rc) ours += v[rc].ours, freeN += !v[rc].state;
                if (ours > maxOurs) maxOurs = ours;
                if (freeN < minFree) minFree = freeN;
            }
            sprintf(b, "caps: %s, %d game records, 3000 kills in 30 rooms all dropping (128-record pool): at most %d lying "
                       "(cap 64), %d in one room (cap 10), never fewer than %d free (>= 16)", kDropLevelName[lvl],
                    game, maxOurs, maxRoom, minFree);
            Check(maxOurs == (game + 64 + 16 <= 128 ? 64 : 128 - game - 16) && maxRoom == 10 && minFree >= 16, b);
        }
    {   // the stock pool (PickupPool=0): 32 records, 16 kept free: at most 16 of ours, as before
        int ours = 0, n;
        g_dropPureRecN = 32;
        memset(v, 0, sizeof v);
        for (n = 0; n < 100; ++n) {
            int r2;
            if (!DropPoolPlan(v, 5, n % 7, DROP_ABUNDANT, 0x50000000u + (unsigned)n, &recycle)) continue;
            for (r2 = 0; r2 < DROP_REC_N && v[r2].state; ++r2) {}
            v[r2].state = 1, v[r2].active = 1, v[r2].ours = 1, v[r2].stage = 5, v[r2].room = n % 7, v[r2].tier = DRT_WEAK;
            v[r2].key = 0x50000000u + (unsigned)n, v[r2].seq = n + 1, ++ours;
        }
        Check(ours == 16, "caps: the stock pool (32 records): 16 drops lie at most (the 16 kept free come first)");
    }
    {   // farming at the cap: every pickup frees a place at once, the next kill drops again
        int ok = 1, n, taken = 0;
        g_dropPureRecN = 128;
        memset(v, 0, sizeof v);
        for (j = 0; j < 64; ++j)
            v[j].state = 1, v[j].active = 1, v[j].ours = 1, v[j].stage = 3, v[j].room = j % 8, v[j].tier = DRT_TOP, v[j].key = 900u + j, v[j].seq = j + 1;
        ok &= !DropPoolPlan(v, 3, 9, DROP_NORMAL, 5000u, &recycle);  // 64 rare drops lying: none may make way
        for (n = 0; n < 200; ++n) {
            const int t = n % 64, rm = 9 + n % 40;  // the player takes one (PickupRecordClear: state / active 0) ...
            ok &= !DropPoolPlan(v, 3, rm, DROP_NORMAL, 6000u + (unsigned)n, &recycle);  // (at the cap: no drop before it)
            v[t].state = 0, v[t].active = 0, v[t].ours = 0, ++taken;
            ok &= DropPoolPlan(v, 3, rm, DROP_NORMAL, 6000u + (unsigned)n, &recycle) && recycle < 0;  // ... and the next kill drops
            v[t].state = 1, v[t].active = 1, v[t].ours = 1, v[t].stage = 3, v[t].room = rm, v[t].tier = DRT_TOP;
            v[t].key = 6000u + (unsigned)n, v[t].seq = 65 + n;
        }
        sprintf(b, "caps: farming at the cap: %d pickups, each frees its place at once for the next drop (no budget)", taken);
        Check(ok, b);
    }
    {   // the drop number: renumbered 1..n in order before it reaches 0xF00, never needed below it
        int newSeq[DROP_REC_MAX], n, okOrder = 1, okKeep, seqTop = 0, maxSeq, renum = 0;
        g_dropPureRecN = 128;
        memset(v, 0, sizeof v);
        for (j = 0; j < 40; ++j) v[j * 3].state = 1, v[j * 3].active = 1, v[j * 3].ours = 1, v[j * 3].seq = 100 + 7 * j;
        v[1].state = 1, v[1].active = 1;  // one of the game's
        Check(DropSeqRenumber(v, DROP_REC_N, newSeq) == 0, "seq: highest 373: nothing to renumber");
        for (j = 0; j < 40; ++j) v[j * 3].seq = 0xF00 + ((j * 17) % 40);  // near the top, shuffled
        v[3].seq = v[6].seq;                                             // a tie: the lower record first
        n = DropSeqRenumber(v, DROP_REC_N, newSeq);
        for (j = 0; j < 128; ++j)
            for (k = 0; k < 128; ++k)
                if (v[j].ours && v[k].ours && j != k && (v[j].seq < v[k].seq || (v[j].seq == v[k].seq && j < k)) && !(newSeq[j] < newSeq[k])) okOrder = 0;
        okKeep = newSeq[1] == 0 && newSeq[2] == 0;
        for (j = 0, k = 0; j < 128; ++j) k = newSeq[j] > k ? newSeq[j] : k;
        Check(n == 40 && okOrder && okKeep && k == 40, "seq: near 0xF00: the 40 lying drops become 1..40 in their order (ties: the lower record), the game's untouched");
        // endless farming: 64 lying, the oldest taken and a new one given 20000 times: the number stays below 4096 and the
        // newest is always the highest (the recycle and the save's newest-first keep working)
        memset(v, 0, sizeof v);
        for (j = 0; j < 64; ++j) v[j].state = 1, v[j].active = 1, v[j].ours = 1, v[j].seq = j + 1;
        for (n = 0; n < 20000; ++n) {
            int oldest = -1, i;
            for (i = 0; i < 64; ++i) if (oldest < 0 || v[i].seq < v[oldest].seq) oldest = i;
            for (i = 0, maxSeq = 0; i < 64; ++i) maxSeq = v[i].seq > maxSeq ? v[i].seq : maxSeq;
            if (maxSeq >= DROP_SEQ_RENUM && DropSeqRenumber(v, DROP_REC_N, newSeq) > 0) {
                for (i = 0; i < 64; ++i) v[i].seq = newSeq[i];
                for (i = 0, maxSeq = 0; i < 64; ++i) maxSeq = v[i].seq > maxSeq ? v[i].seq : maxSeq;
                ++renum;
            }
            v[oldest].seq = (maxSeq + 1) & 0xFFF;  // as DropOnEvent's marker word
            if (v[oldest].seq == 0 || v[oldest].seq <= maxSeq) okOrder = 0;
            if (v[oldest].seq > seqTop) seqTop = v[oldest].seq;
        }
        sprintf(b, "seq: 20000 drops through 64 places: renumbered %d times, the highest number %d (< 4096), every new drop "
                   "the newest", renum, seqTop);
        Check(okOrder && seqTop < 4096 && renum > 0, b);
    }
    g_dropPureRecN = 32;
}

// v3.38 DR338 / DR338c (staging/v338_feedback/w3_drops/PLAN.md, BUILD_NOTES "Follow-up c"): the four levels Off / Rare /
// Normal / Abundant, the ini names ("Generous" reads as Abundant), and the user's FINAL design: one roll a kill / full
// down by class (weak, strong, ghost, named ghost, Walter), Rare x0.5, Abundant x2, shares common 1:1:1, uncommon Kit 2 :
// Candle 1, rare 1:1:1:1, the owned-gun rule; every item's exact chance per class and level, with and without each gun;
// no falloff for a ghost's later downs; the keys / salts / seed of v3.37.
static int SharePick(const DropItem *t, int nItems, int owned, int *cnt)  // DropPick over 360000 evenly spaced u
{
    int i, n = 0;
    memset(cnt, 0, sizeof(int) * 16);
    for (i = 0; i < 360000; ++i) {
        const int it = DropPick(t, nItems, ((float)i + 0.5f) / 360000.0f, owned);
        if (it) ++cnt[it & 15], ++n;
    }
    return n;
}
static int ShareIs(const int *cnt, int n, int item, double want) { return fabs((double)cnt[item & 15] / n - want) < 0.0005; }
static const int kAllItems[10] = { 0x09, 0x01, 0x02, 0x0B, 0x04, 0x08, 0x0A, 0x03, 0x05, 0x06 };  // (0x06: never a drop)
static const int kOwnSets[4] = { DROP_NEED_PISTOL | DROP_NEED_REVOLVER, DROP_NEED_PISTOL, DROP_NEED_REVOLVER, 0 };
static const char *const kOwnName[4] = { "both guns", "the pistol only", "the revolver only", "no gun" };
// the expected chance of one item from one roll, written out from the user's table (independent of DropItemChance)
static double ExpectItem(int level, int cls, int item, int owned)
{
    static const double kN[5][3] = { { 0.23854, 0.01042, 0.00104 }, { 0.20625, 0.04167, 0.00208 }, { 0.16146, 0.08333, 0.00521 },
                                     { 0.10417, 0.08333, 0.0625 }, { 0.14584, 0.08333, 0.02083 } };  // v3.83 DS: the x 25/12 table
    const double m = level == DROP_VRARE ? 0.25 : level == DROP_RARE ? 0.5 : level == DROP_NORMAL ? 1.0 : level == DROP_ABUNDANT ? 2.0 : 0.0;
    const int p = (owned & DROP_NEED_PISTOL) != 0, rv = (owned & DROP_NEED_REVOLVER) != 0;
    const double c = kN[cls][0] * m, u = kN[cls][1] * m, r = kN[cls][2] * m;
    switch (item) {
    case 0x09: return c / (1 + p + rv);
    case 0x01: return p ? c / (1 + p + rv) : 0.0;
    case 0x02: return rv ? c / (1 + p + rv) : 0.0;
    case 0x0B: return u * 2.0 / 3.0;
    case 0x04: return u / 3.0;
    case 0x08: case 0x0A: case 0x05: return r / (3 + p);
    case 0x03: return p ? r / (3 + p) : 0.0;
    }
    return 0.0;
}
static void TestLevels338(void)
{
    char b[400];
    int lvl, i, c;
    // -- the table (the user's final design)
    {
        static const double kN[5][5] = { { 21.25, 3, 0.6, 0.1, 0.05 }, { 17.575, 6, 1.2, 0.15, 0.075 }, { 15.025, 8, 1.6, 0.25, 0.125 }, { 10.5, 8, 5, 1, 0.5 }, { 11, 8, 3.5, 1.5, 1 } };  // v3.84 RC
        int ok = DROP_LEVELS == 5 && DROP_OFF == 0 && DROP_VRARE == 1 && DROP_RARE == 2 && DROP_NORMAL == 3 && DROP_ABUNDANT == 4 && DRC_N == 5 && DRG_N == 5;  // v3.80 G1: five rarities (legendary and mythic are 0 in every class)
        Check(ok, "levels: 0 Off, 1 Very Rare, 2 Rare, 3 Normal, 4 Abundant (the Options row's order); 5 classes, 5 groups");
        for (c = 0, ok = 1; c < DRC_N; ++c)
            for (i = 0; i < DRG_N; ++i) ok &= fabs(DropClassChance(DROP_NORMAL, c, i) * 100.0 - kN[c][i]) < 1e-5;
        Check(ok, "classes on Normal (c / u / r / l / m %, v3.84 RC): weak 21.25 / 3 / 0.6 / 0.1 / 0.05, strong 17.575 / 6 / 1.2 / 0.15 / 0.075, ghost 15.025 / 8 / 1.6 / 0.25 / 0.125, named 10.5 / 8 / 5 / 1 / 0.5, Walter 11 / 8 / 3.5 / 1.5 / 1");
        for (c = 0, ok = 1; c < DRC_N; ++c)
            for (i = 0; i < DRG_N; ++i)
                ok &= fabsf(DropClassChance(DROP_RARE, c, i) - 0.5f * DropClassChance(DROP_NORMAL, c, i)) < 1e-8f &&
                      fabsf(DropClassChance(DROP_ABUNDANT, c, i) - 2.0f * DropClassChance(DROP_NORMAL, c, i)) < 1e-8f &&
                      DropClassChance(DROP_OFF, c, i) == 0.0f && DropClassChance(DROP_LEVELS, c, i) == 0.0f;
        Check(ok, "levels: Rare = x0.5 and Abundant = x2 of every class's every group; Off and an out-of-range level: 0");
        for (c = 0, ok = 1; c < DRC_N; ++c)
            ok &= fabsf(DropClassAny(DROP_NORMAL, c) - 0.25f) < 1e-6f && fabsf(DropClassAny(DROP_RARE, c) - 0.125f) < 1e-6f &&
                  fabsf(DropClassAny(DROP_VRARE, c) - 0.0625f) < 1e-6f && fabsf(DropClassAny(DROP_ABUNDANT, c) - 0.5f) < 1e-6f;
        Check(ok && kDropRates[DROP_VRARE].common == 0.0625f && kDropRates[DROP_RARE].common == 0.125f && kDropRates[DROP_NORMAL].common == 0.25f && kDropRates[DROP_ABUNDANT].common == 0.5f,
              "levels: every class gives any item 6.25 / 12.5 / 25 / 50 % a roll (kDropRates.common, loghealth's no-drop check, says the same)");
        for (lvl = DROP_RARE, ok = 1; lvl <= DROP_ABUNDANT; ++lvl)
            ok &= kDropRates[lvl].lyingCap == 64 && kDropRates[lvl].roomCap == 10 && kDropRates[lvl].minFree == 16;
        Check(ok && DROP_AGE_S == 120.0f && kDropRates[DROP_RARE].worldBudget == 4 && kDropRates[DROP_NORMAL].worldBudget == 8 &&
                  kDropRates[DROP_ABUNDANT].worldBudget == 15, "levels: the same caps (64 / 10 / 16 free) and the 2-minute fade on every level");
        Check(DropClassOfTier(DRT_WEAK, -1) == DRC_WEAK && DropClassOfTier(DRT_STRONG, -1) == DRC_STRONG && DropClassOfTier(DRT_GHOST, -1) == DRC_GHOST &&
                  DropClassOfTier(DRT_TOP, DI_CYNTHIA) == DRC_NAMED && DropClassOfTier(DRT_TOP, DI_RICHARD) == DRC_NAMED &&
                  DropClassOfTier(DRT_TOP, DI_WALTER) == DRC_WALTER && DropClassOfTier(DRT_NONE, -1) < 0,
              "classes: weak / strong monsters, ghosts, the named ghosts (and their copies: same identity), Walter his own");
    }
    // -- the groups and their shares, exact (DropPick over evenly spaced rolls), with and without each gun
    {
        int cnt[16], k, n;
        Check(DROP_N_COMMON == 3 && DROP_N_UNCOMMON == 2 && DROP_N_RARE == 4 && kDropCommon[0].item == 0x09 && kDropCommon[1].item == 0x01 &&
                  kDropCommon[2].item == 0x02 && kDropUncommon[0].item == 0x0B && kDropUncommon[1].item == 0x04 && kDropRare[0].item == 0x08 &&
                  kDropRare[1].item == 0x0A && kDropRare[2].item == 0x03 && kDropRare[3].item == 0x05 &&
                  kDropCommon[1].need == DROP_NEED_PISTOL && kDropCommon[2].need == DROP_NEED_REVOLVER && kDropRare[2].need == DROP_NEED_PISTOL &&
                  !kDropCommon[0].need && !kDropUncommon[0].need && !kDropUncommon[1].need && !kDropRare[0].need && !kDropRare[1].need && !kDropRare[3].need &&
                  kDropUncommon[0].weight == 2 && kDropUncommon[1].weight == 1,
              "groups: common Drink / Pistol / Revolver 1:1:1, uncommon Kit 2 : Candle 1, rare Medallion / Ampoule / Silver / Sword 1:1:1:1; "
              "Pistol and Silver need the pistol, Revolver the revolver");
        for (k = 0; k < 4; ++k) {
            const int ow = kOwnSets[k], p = (ow & DROP_NEED_PISTOL) != 0, rv = (ow & DROP_NEED_REVOLVER) != 0;
            const double cShare = 1.0 / (1 + p + rv), rShare = 1.0 / (3 + p);
            n = SharePick(kDropCommon, DROP_N_COMMON, ow, cnt);
            sprintf(b, "shares: common with %s: Drink %.4f, Pistol %.4f, Revolver %.4f", kOwnName[k], (double)cnt[9] / n, (double)cnt[1] / n, (double)cnt[2] / n);
            Check(n == 360000 && ShareIs(cnt, n, 0x09, cShare) && ShareIs(cnt, n, 0x01, p ? cShare : 0.0) && ShareIs(cnt, n, 0x02, rv ? cShare : 0.0), b);
            n = SharePick(kDropUncommon, DROP_N_UNCOMMON, ow, cnt);
            sprintf(b, "shares: uncommon with %s: Medical Kit %.4f, Holy Candle %.4f (2 : 1)", kOwnName[k], (double)cnt[0xB] / n, (double)cnt[4] / n);
            Check(n == 360000 && ShareIs(cnt, n, 0x0B, 2.0 / 3) && ShareIs(cnt, n, 0x04, 1.0 / 3), b);
            n = SharePick(kDropRare, DROP_N_RARE, ow, cnt);
            sprintf(b, "shares: rare with %s: Medallion %.4f, Ampoule %.4f, Silver %.4f, Sword %.4f", kOwnName[k], (double)cnt[8] / n,
                    (double)cnt[0xA] / n, (double)cnt[3] / n, (double)cnt[5] / n);
            Check(n == 360000 && ShareIs(cnt, n, 0x08, rShare) && ShareIs(cnt, n, 0x0A, rShare) && ShareIs(cnt, n, 0x05, rShare) &&
                      ShareIs(cnt, n, 0x03, p ? rShare : 0.0), b);
        }
    }
    // -- every item's exact chance: DropItemChance = the user's table written out, every class x level x gun set x item
    {
        int ok = 1, nPins = 0, o;
        double worst = 0.0;
        for (lvl = DROP_VRARE; lvl <= DROP_ABUNDANT; ++lvl)
            for (c = 0; c < DRC_N; ++c)
                for (o = 0; o < 4; ++o) {
                    double sum = 0.0;
                    for (i = 0; i < 10; ++i) {
                        const double got = DropItemChance(lvl, c, kAllItems[i], kOwnSets[o]), want = ExpectItem(lvl, c, kAllItems[i], kOwnSets[o]);
                        if (fabs(got - want) > worst) worst = fabs(got - want);
                        ok &= fabs(got - want) < 5e-8;
                        sum += got, ++nPins;
                    }
                    ok &= fabs(sum - 0.25 * kDropRates[lvl].mult) < 1e-7;
                }
        sprintf(b, "chances: %d item chances (3 levels x 5 classes x 4 gun sets x 10 items) equal the user's table (worst %.1e); "
                   "each set adds up to 6.25 / 12.5 / 25 / 50 %%", nPins, worst);
        Check(ok, b);
        // a few by hand (Normal, all guns unless said)
        Check(fabs(DropItemChance(DROP_NORMAL, DRC_WEAK, 0x09, 3) - 0.23854 / 3) < 1e-8 && fabs(DropItemChance(DROP_NORMAL, DRC_WEAK, 0x0B, 3) - 0.01042 * 2 / 3) < 1e-8 &&
                  fabs(DropItemChance(DROP_NORMAL, DRC_WEAK, 0x03, 3) - 0.00104 / 4) < 1e-9 && fabs(DropItemChance(DROP_NORMAL, DRC_STRONG, 0x04, 3) - 0.04167 / 3) < 1e-8 &&
                  fabs(DropItemChance(DROP_NORMAL, DRC_GHOST, 0x05, 3) - 0.00521 / 4) < 1e-9 && fabs(DropItemChance(DROP_NORMAL, DRC_NAMED, 0x08, 3) - 0.015625) < 1e-8 &&
                  fabs(DropItemChance(DROP_NORMAL, DRC_NAMED, 0x08, 2) - 0.0208333) < 1e-7 && fabs(DropItemChance(DROP_NORMAL, DRC_WALTER, 0x0A, 3) - 0.0052075) < 1e-8 &&
                  fabs(DropItemChance(DROP_ABUNDANT, DRC_NAMED, 0x03, 3) - 0.03125) < 1e-8 && DropItemChance(DROP_ABUNDANT, DRC_NAMED, 0x03, 2) == 0.0 &&
                  fabs(DropItemChance(DROP_RARE, DRC_GHOST, 0x09, 0) - 0.08073) < 1e-8 && fabs(DropItemChance(DROP_ABUNDANT, DRC_STRONG, 0x02, 2) - 0.20625) < 1e-8,
              "chances by hand: Normal weak Drink 3.817 %, Kit 0.333 %, Silver 0.0125 %; strong Candle 0.667 %; ghost Sword 0.0625 %; "
              "named Medallion 0.75 % (1 % without the pistol); Walter Ampoule 0.25 %; Abundant named Silver 1.5 % (0 without the pistol); "
              "Rare ghost Drink with no gun 3.875 %; Abundant strong Revolver with the revolver only 9.9 %");
    }
    // -- the real rolls (DropDecideClass) give each item at its exact chance: every level x class x gun set, 400000 rolls
    {
        int o, okAll = 1, never = 1;
        double worstZ = 0.0;
        for (lvl = DROP_VRARE; lvl <= DROP_ABUNDANT; ++lvl)
            for (c = 0; c < DRC_N; ++c)
                for (o = 0; o < 4; ++o) {
                    const int N = 400000;
                    int cnt[16], j;
                    memset(cnt, 0, sizeof cnt);
                    for (j = 0; j < N; ++j) {
                        const unsigned key = DropRollKey(DropKeyKill(2 + j % 7, 0x02000000u + (unsigned)j, 7, 0), 0xD338C000u + (unsigned)(lvl * 64 + c * 4 + o));
                        const int it = DropDecideClass(lvl, c, key, kOwnSets[o]);
                        if (it) ++cnt[it & 15];
                    }
                    for (i = 0; i < 10; ++i) {
                        const double p = ExpectItem(lvl, c, kAllItems[i], kOwnSets[o]), sd = sqrt(p * (1.0 - p) / N) + 1e-9;
                        const double z = fabs((double)cnt[kAllItems[i] & 15] / N - p) / sd;
                        if (p == 0.0 && cnt[kAllItems[i] & 15]) never = 0;
                        if (p > 0.0 && z > worstZ) worstZ = z;
                        if (p > 0.0 && z > 4.5) okAll = 0;
                    }
                }
        sprintf(b, "rolls: 3 levels x 5 classes x 4 gun sets x 400000 rolls: every item within tolerance of its exact chance (worst %.2f "
                   "standard deviations); never an item a gun not owned excludes", worstZ);
        Check(okAll && never, b);
    }
    // -- no falloff: a ghost's every down rolls the same full chance (the down number changes nothing)
    {
        int same = 1, n = 0, d;
        for (i = 0; i < 200000; ++i) {
            const unsigned key = DropRollKey(DropKeyKill(3, 0xFFFF0000u + (unsigned)i, 0x0B, 0), 0x0FA11u);
            const int it0 = DropDecideGhost(DROP_NORMAL, 0, key, 3);
            for (d = 1; d < 6; ++d) same &= DropDecideGhost(DROP_NORMAL, d, key, 3) == it0;
            same &= DropDecideGhost(DROP_NORMAL, 255, key, 3) == it0 && DropDecideClass(DROP_NORMAL, DRC_GHOST, key, 3) == it0;
            n += it0 != 0;
        }
        for (d = 0, i = 1; d < 300; ++d) i &= DropGhostChance(DROP_NORMAL, d) == DropClassAny(DROP_NORMAL, DRC_GHOST);
        sprintf(b, "no falloff: a ghost's downs 1, 2 .. 6 and 256 roll the same (%.2f %% of 200000 first downs drop; 25 %% expected); "
                   "DropGhostChance is the full chance for every down", 100.0 * n / 200000);
        Check(same && i && fabs(n / 200000.0 - 0.25) < 0.005, b);
    }
    // -- a drop's marker tier: a rare-group item never makes way at the lying cap, whatever rolled it
    Check(DropMarkTier(DRT_GHOST, 0x05) == DRT_TOP && DropMarkTier(DRT_STRONG, 0x03) == DRT_TOP && DropMarkTier(DRT_WEAK, 0x08) == DRT_TOP &&
              DropMarkTier(DRT_GHOST, 0x0B) == DRT_STRONG && DropMarkTier(DRT_WEAK, 0x04) == DRT_STRONG && DropMarkTier(DRT_GHOST, 0x09) == DRT_GHOST &&
              DropMarkTier(DRT_WEAK, 0x01) == DRT_WEAK && DropMarkTier(DRT_STRONG, 0x02) == DRT_STRONG && DropGroupOf(0x03) == DRG_RARE &&
              DropGroupOf(0x04) == DRG_UNCOMMON && DropGroupOf(0x02) == DRG_COMMON && DropGroupOf(0x06) < 0,
          "marker: rare items rank as top (never taken away), uncommon as strong, common keep their tier; DropGroupOf");
    // -- the ini: names, "Generous" = Abundant, anything else Off (a number too, as in every build before)
    {
        static const struct { const char *text; int level; } kIni[] = {
            { "Off", 0 }, { "Very Rare", 1 }, { "very rare", 1 }, { "VERY RARE", 1 }, { "Rare", 2 }, { "Normal", 3 }, { "Abundant", 4 }, { "abundant", 4 }, { "RARE", 2 }, { "Generous", 4 },
            { "generous", 4 }, { "GENEROUS", 4 }, { "VeryRare", 0 }, { "", 0 }, { "0", 0 }, { "1", 0 }, { "2", 0 }, { "3", 0 }, { "Generous ", 0 },
            { "Gen", 0 }, { "x2", 0 }, { "Abundant but this text runs on past the menu's 32-byte read", 0 } };
        char buf[32], small[6];
        int ok = 1, k;
        for (k = 0; k < (int)(sizeof kIni / sizeof kIni[0]); ++k) {
            const int v = DropLevelOfText(kIni[k].text);
            if (v != kIni[k].level) {
                printf("      ini \"%s\" -> %d, expected %d\n", kIni[k].text, v, kIni[k].level);
                ok = 0;
            }
        }
        Check(ok && DropLevelOfText(NULL) == 0, "ini: Off / Very Rare / Rare / Normal / Abundant by name (any case); a saved v3.37 \"Generous\" is Abundant; "
                                              "any other text (numbers included) is Off, as before");
        strcpy(buf, "Generous");
        ok = DropIniAlias(buf, sizeof buf) && !strcmp(buf, "Abundant");
        strcpy(buf, "Normal");
        ok &= !DropIniAlias(buf, sizeof buf) && !strcmp(buf, "Normal");
        strcpy(small, "Gene");
        ok &= !DropIniAlias(small, sizeof small) && !strcmp(small, "Gene");
        strcpy(buf, "Generous");
        ok &= !DropIniAlias(buf, 8) && !strcmp(buf, "Generous");  // (too small for "Abundant": left alone, never overrun)
        Check(ok, "ini: DropIniAlias rewrites only \"Generous\" (to \"Abundant\"), never past the buffer");
        Check(!strcmp(kDropLevelName[0], "Off") && !strcmp(kDropLevelName[1], "Very Rare") && !strcmp(kDropLevelName[2], "Rare") && !strcmp(kDropLevelName[3], "Normal") &&
                  !strcmp(kDropLevelName[4], "Abundant"), "ini: the names in the Options row's order");
    }
    // -- the keys / salts / seed are v3.37's: v3.37's own rules recomputed from today's draws give v3.37's pinned patterns;
    // today's roll is the one draw 12 against the class's chance, kill by kill
    {
        // from the v3.37 source (base_src drops.inc, 2026-11-21): Normal / Generous, weak (draw 3), strong (1, 3), top (4), ghost (8)
        static const struct { int level, t, n; unsigned h; } kGold[] = {
            { DROP_NORMAL, 0, 2451, 0xE15C4076u }, { DROP_NORMAL, 1, 3146, 0x35D653B3u }, { DROP_NORMAL, 2, 3962, 0x5342F507u },
            { DROP_NORMAL, 3, 548, 0x861D33FFu }, { DROP_ABUNDANT, 0, 5047, 0xBEA9AE9Au }, { DROP_ABUNDANT, 1, 6541, 0xD3350A7Au },
            { DROP_ABUNDANT, 2, 7989, 0xF5F7717Cu }, { DROP_ABUNDANT, 3, 1143, 0x96926E00u } };
        static const struct { float common, uncommon, rare, ghost; } kV337[2] = { { 0.12f, 0.04f, 0.20f, 0.05f }, { 0.25f, 0.10f, 0.40f, 0.10f } };
        static const int kCls[4] = { DRC_WEAK, DRC_STRONG, DRC_NAMED, DRC_GHOST };
        int k, ok = 1, okNow = 1;
        for (k = 0; k < 8; ++k) {
            const int g = kGold[k].level == DROP_ABUNDANT, t = kGold[k].t;
            unsigned h = 2166136261u;
            int n = 0;
            for (i = 0; i < 20000; ++i) {
                const unsigned key = DropRollKey(DropKeyKill(2 + i % 7, 0x02000000u + (unsigned)i * 13u, 7, 0), 0x0BADF00Du + (unsigned)(i >> 5));
                const float gc = kV337[g].ghost * (i % 3 == 0 ? 1.0f : i % 3 == 1 ? 0.5f : 0.25f);
                const int d = t == 0 ? DropU01(key, 3) < kV337[g].common
                            : t == 1 ? DropU01(key, 1) < kV337[g].uncommon || DropU01(key, 3) < kV337[g].common
                            : t == 2 ? DropU01(key, 4) < kV337[g].rare : DropU01(key, 8) < gc;
                {   // (the sum in the code's own float order: r + n + c)
                    const float r = DropClassChanceV64(kGold[k].level, kCls[t], DRG_RARE), un = DropClassChanceV64(kGold[k].level, kCls[t], DRG_UNCOMMON);
                    const float cc = DropClassChanceV64(kGold[k].level, kCls[t], DRG_COMMON);
                    okNow &= (DropDecideClass(kGold[k].level, kCls[t], key, 3) != 0) == (DropU01(key, 12) < r + un + cc);
                }
                n += d;
                h = (h ^ (unsigned)d) * 16777619u;
            }
            if (n != kGold[k].n || h != kGold[k].h) {
                printf("      %s tier %d: %d drops, hash %08X (v3.37: %d, %08X)\n", kDropLevelName[kGold[k].level], t, n, h, kGold[k].n, kGold[k].h);
                ok = 0;
            }
        }
        Check(ok, "keys: v3.37's rules on today's draws (keys, salts 1 / 3 / 4 / 8, the seed) give v3.37's pinned patterns exactly");
        Check(okNow, "keys: today's roll drops exactly when draw 12 is below the class's r + u + c");
    }
}

// ================================================================ v3.65 RZ365D: Supply Weights and weapon drops
// (DESIGN.md section 10 "drops_test (W-D)": identical items on L_supply + ClassTilt 1; the weighted path keeps the drop
// chance T for any weights with an eligible item, incl. every weapon owned, weapons out by mode 1 and no gun; "nothing
// eligible"; weapon eligibility; G-S6; ClassTilt 0; r3's API checks for W-E: DropRecOurs vs 'PD', the owned-weapon clear
// on our records only, the pool plan counting PD records as used, DropModelResident's file test)
static unsigned WKey(unsigned i, unsigned salt) { return DropHash4(i, salt, 0x365D0001u, i >> 7); }
static WtMask WAllEntries(void) { return WT_ALL(WT_N_SUPPLY); }
static int WEntry(const char *key)
{
    int i;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if (!strcmp(kWtSupply[i].key, key)) return i;
    printf("no entry %s\n", key);
    exit(2);
}
// a share vector from named ratios (WtApportion to 10000, as W-R's store holds them)
static void WShares(unsigned *s, const char *const *keys, const unsigned *ratio, int n)
{
    unsigned w[WT_N_SUPPLY];
    int i;
    memset(w, 0, sizeof w);
    for (i = 0; i < n; ++i) w[WEntry(keys[i])] = ratio[i];
    WtApportion(WT_TOTAL, w, WT_N_SUPPLY, s);
}
// the analytic P(entry) of one roll on the weighted two-stage path (an independent model of DESIGN 7): the band by
// stage 1's masses, an ineligible band redrawn by the eligible bands' masses, the entry by its share in its band
static void WExpect(int level, int cls, const DropWtIn *in, double *p, double *pNone)
{
    double m[DRW_N], sumOk = 0.0, lost = 0.0, tot[DRW_N];
    int ok[DRW_N], i, g;
    DropWtMasses(level, cls, in->s, in->rar, m);
    for (g = 0; g < DRW_N; ++g) tot[g] = 0.0, ok[g] = 0;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if ((in->elig >> i & 1u) && in->s[i]) tot[DtRar(in->rar, i)] += in->s[i], ok[DtRar(in->rar, i)] = 1;
    for (g = 0; g < DRW_N; ++g) {
        if (ok[g]) sumOk += m[g];
        else lost += m[g];
    }
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        const int b = DtRar(in->rar, i);
        p[i] = 0.0;
        if (!(in->elig >> i & 1u) || !in->s[i] || !ok[b]) continue;
        p[i] = (m[b] + (sumOk > 0.0 ? lost * m[b] / sumOk : 0.0)) * in->s[i] / tot[b];
    }
    *pNone = sumOk > 0.0 ? 0.0 : lost;
}
// N keys of one setting: every key drops exactly when draw 12 < T (or, nothing eligible, never); the entries' rates
// against WExpect within 5 sigma (+ 2e-5); returns the checks' result, *drawn counts per entry
static int WRun(int level, int cls, const DropWtIn *in, int n, unsigned salt, int *redrawn, char *why, size_t whyN)
{
    double m[DRW_N], p[WT_N_SUPPLY], pNone;
    int cnt[WT_N_SUPPLY], i, exact = 1, rates = 1, none = 0, red = 0, worst = -1;
    const float T = DropWtMasses(level, cls, in->s, in->rar, m);
    double worstZ = 0.0;
    memset(cnt, 0, sizeof cnt);
    for (i = 0; i < n; ++i) {
        DropWtOut o;
        const unsigned key = WKey((unsigned)i, salt);
        const int item = DropDecideW(level, cls, key, in, &o);
        const int hit = DropU01(key, 12) < T;
        if (in->elig ? (item != 0) != hit : item != 0) exact = 0;
        if (item) {
            const int e = WtItemIndex(item);
            if (e < 0 || !(in->elig >> e & 1u) || o.entry != e) exact = 0;
            else ++cnt[e];
            red += o.from >= 0;
        } else if (hit) {
            ++none;
            if (o.outcome != DWO_NONE) exact = 0;
        } else if (o.outcome != DWO_LOST) {
            exact = 0;
        }
    }
    WExpect(level, cls, in, p, &pNone);
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        const double ph = (double)cnt[i] / n, sd = sqrt(p[i] * (1.0 - p[i]) / n), z = fabs(ph - p[i]);
        if (z > 5.0 * sd + 2e-5 + 1.0 / n) rates = 0;  // v3.84 RM: + one count of slack (a share-1 entry at p 7e-7 can show one hit in 10^4 keys: Poisson, not Gaussian)
        if (sd > 0.0 && z / sd > worstZ) worstZ = z / sd, worst = i;
        if (p[i] == 0.0 && cnt[i]) rates = 0;  // an ineligible entry never drops
    }
    if (redrawn) *redrawn = red;
    if (why) sprintf_s(why, whyN, "exact %d, rates %d (worst %s %.1f sigma), %d nothing eligible", exact, rates,
                       worst >= 0 ? kWtSupply[worst].key : "-", worstZ, none);
    return exact && rates;
}
static unsigned char g_rec[0x80];
static void WMakeRec(int item, unsigned magic, int sdCheck)  // a fake pickup record lying in 3:5 with a marker
{
    const unsigned w74 = magic << 16 | 0x3000u | 7u, key = 0x12345678u;
    float x = 100.0f, z = -50.0f;
    memset(g_rec, 0, sizeof g_rec);
    g_rec[0] = 1, *(short *)(g_rec + 2) = 1, *(short *)(g_rec + 6) = 3, *(short *)(g_rec + 8) = 5;
    memcpy(g_rec + 0x10, &x, 4), memcpy(g_rec + 0x18, &z, 4);
    *(int *)(g_rec + 0x38) = item;
    *(unsigned *)(g_rec + 0x70) = DropAgeWord(1000u, 0);
    *(unsigned *)(g_rec + 0x74) = w74;
    *(unsigned *)(g_rec + 0x78) = key;
    // sdCheck 1: the check word DropMarkCheck makes over this very word (as an 'SD' drop would carry); 0: another salt
    *(unsigned *)(g_rec + 0x7C) = sdCheck ? DropMarkCheck(w74, key, item, 3, 5, *(unsigned *)(g_rec + 0x10), *(unsigned *)(g_rec + 0x18))
                                          : DropHash4(w74 ^ 0x5044u, key, 0x50440001u, (unsigned)item);
}
// v3.84 RC: v3.79 .. v3.83's allocation (the supplies' old classes, every weapon By Share): the tests of the By Share band pass it as in.rar
static unsigned char g_rar379[WT_N_SUPPLY];
static const unsigned char *Rar379(void)
{
    static const unsigned char kSup[9] = { WTD_COMMON, WTD_RARE, WTD_UNCOMMON, WTD_COMMON, WTD_COMMON, WTD_RARE, WTD_UNCOMMON, WTD_RARE, WTD_RARE };
    int i;
    for (i = 0; i < WT_N_SUPPLY; ++i) g_rar379[i] = i < 9 ? kSup[i] : (unsigned char)WTD_WEAPON;
    return g_rar379;
}
static void TestWeights365(void)
{
    char b[400], why[200];
    static const unsigned kOwn[4] = { DROP_NEED_PISTOL | DROP_NEED_REVOLVER, DROP_NEED_PISTOL, DROP_NEED_REVOLVER, 0 };
    // v3.105.0 EILEEN WPN: hers are out of DropMaskOf's masks (DropHersMask puts them in): Henry's weapons here
    const WtMask weapons = WtMaskWeapons() & ~WT_HERS_MASK, neverDrop = WtMaskNeverDrop(), all = WAllEntries() & ~WT_HERS_MASK;
    unsigned s[WT_N_SUPPLY];
    DropWtIn in;
    int lv, cls, o, i, ok;
    const unsigned char *g3 = Rar379();
    printf("---- v3.65 RZ365D: Supply Weights and weapon drops\n");
    // the tables
    Check(DropWtD(DRG_COMMON) == 1896 && DropWtD(DRG_UNCOMMON) == 1538 && DropWtD(DRG_RARE) == 2529 && DropWtD(DRG_LEGENDARY) == 2549 &&
              DropWtD(DRG_MYTHIC) == 1488 && DropWtD(DRG_WEAPON) == 0 && DropWtD(DRG_COMMON) == DtBandD(DTG_COMMON) && DropWtD(DRG_MYTHIC) == DtBandD(DTG_MYTHIC),
          "weights: D_g = the default shares' class sums 1896 / 1538 / 2529 / 2549 / 1488 (weapons 0; v3.85 CAL2: pinned on the new classes and shares, weapons 20 bp)");
    ok = 1;
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        const int it = kWtSupply[i].item, g = kWtSupply[i].drop;
        ok &= g < DRG_WEAPON;  // v3.84 RC: every entry is classed by default
        if (kWtSupply[i].flags & WTF_WEAPON) ok &= DropGroupOf(it) < 0;
        else ok &= DropGroupOf(it) >= 0 && g3[i] == DropGroupOf(it);  // (v3.64's legacy group = v3.79's class)
        ok &= (kWtSupply[i].flags & WTF_NEED_PISTOL ? 1 : 0) == (it == 0x01 || it == 0x03) &&
              (kWtSupply[i].flags & WTF_NEED_REVOLVER ? 1 : 0) == (it == 0x02);
        ok &= strcmp(DropItemName(it), "?") != 0;
    }
    Check(ok, "weights: every entry classed (v3.84 RC); a supply's v3.64 group (DropGroupOf) is its v3.79 class; the gun needs match DROP_NEED_*, every entry has a name");
    ok = 1;
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        const int it = kWtSupply[i].item;
        const int never = it == 0x10 || it == 0x34;  // v3.67 WP367: was also 0x11, 0x2F, 0x30, 0x31, 0x35 (the hook's)
        const int hook = it == 0x11 || it == 0x2F || it == 0x30 || it == 0x31 || it == 0x35;
        ok &= ((neverDrop >> i & 1u) != 0) == never && ((WtMaskNoScript(0) >> i & 1u) != 0) == hook;
        ok &= ((WtItemMaskOfFlags(WTF_NO_TEXT) >> i & 1u) != 0) == never && !(WtMaskNoScript(~0ull) >> i & 1u);
    }
    Check(ok, "weights: v3.67 never drops = the Pistol and the Torch (no pickup text); the Revolver, Spade, Rusty Axe, Pickaxe and Chainsaw need the hook's script (no script without it)");
    Check(!strcmp(DropItemName(0x13), "Paper-Cutting Knife") && !strcmp(DropItemName(0x17), "3-Wood") && !strcmp(DropItemName(0x33), "Bug Spray") &&
              !strcmp(DropItemName(0x09), "Nutrition Drink") && !strcmp(DropItemName(0x36), "?"),
          "weights: DropItemName names the weapons as RzItemName");
    // 1. the legacy path: L_supply + ClassTilt 1 is v3.64's DropDecideClass, every class x level x gun state x 10^5 keys
    Check(!WtLegacySupply(kWtLSupply, 1) && !WtLegacySupply(kWtLSupply, 0), "legacy: WtLegacySupply never holds (v3.84 RC: v3.64's draw retired; the path below stays for its test)");
    ok = 1;
    for (lv = 1; lv < DROP_LEVELS; ++lv)
        for (cls = 0; cls < DRC_N; ++cls)
            for (o = 0; o < 4; ++o) {
                memset(&in, 0, sizeof in);
                in.s = kWtLSupply, in.legacy = 1, in.tilt = 1, in.owned = (int)kOwn[o];
                for (i = 0; i < 100000; ++i) {
                    DropWtOut out;
                    const unsigned key = WKey((unsigned)i, (unsigned)(lv * 100 + cls * 10 + o));
                    if (DropDecideW(lv, cls, key, &in, &out) != DropDecideClass(lv, cls, key, (int)kOwn[o]) || out.path != DWP_LEGACY) ok = 0;
                }
            }
    Check(ok, "legacy: identical items to v3.64's DropDecideClass for every class x level x {both guns, pistol, revolver, none} x 10^5 keys");
    // 2. L_supply forced onto the weighted path: the same drop decision for every key, the same rates
    ok = 1;
    for (cls = 0; cls < DRC_N; ++cls)
        for (o = 0; o < 4; ++o) {
            memset(&in, 0, sizeof in);
            in.s = kWtLSupply, in.tilt = 1, in.owned = (int)kOwn[o];
            in.elig = DropEligOf(kWtLSupply, (int)kOwn[o], 0, weapons, 0, 0, 1);
            ok &= WRun(DROP_NORMAL, cls, &in, 200000, 0x100u + (unsigned)(cls * 4 + o), NULL, why, sizeof why);
            // v3.84 RC: the class table moved off v3.83's (kept only for the retired draw), so the key-by-key match with it is gone; WRun checks u < T
        }
    Check(ok, "weighted (L_supply on the weighted path): every key drops exactly when u < T; item rates as the model's bands and shares (v3.84 RC)");
    {   // v3.84 RC (T1'): the masses with the DEFAULT shares are the class table's five chances exactly
        double m[DRW_N];
        ok = 1;
        for (cls = 0; cls < DRC_N; ++cls) {
            DropWtMasses(DROP_NORMAL, cls, kWtDefSupply, NULL, m);
            for (i = 0; i < DRG_N; ++i) ok &= fabs(m[i] - DropClassChance(DROP_NORMAL, cls, i)) < 1e-6;
            ok &= m[DRG_WEAPON] == 0.0;
        }
        Check(ok, "weighted: the default shares' stage-1 masses are the class table's five chances (no By Share weapons; v3.84 RC T1')");
    }
    // 3. the 1-bp regressions take the weighted path (WtLegacySupply false) and keep the chance
    {
        unsigned s1[WT_N_SUPPLY];
        memcpy(s1, kWtLSupply, sizeof s1);
        s1[WEntry("Drink")] = 3182, s1[WEntry("Candle")] = 138;
        memset(&in, 0, sizeof in);
        in.s = s1, in.tilt = 1, in.owned = 3, in.elig = DropEligOf(s1, 3, 0, weapons, 0, 0, 1);
        ok = !WtLegacySupply(s1, 1);
        for (cls = 0; cls < DRC_N; ++cls) ok &= WRun(DROP_ABUNDANT, cls, &in, 200000, 0x300u + (unsigned)cls, NULL, why, sizeof why);
        Check(ok, "weighted: L_supply with 1 bp moved (Drink 3182, Candle 138) is not legacy; chance T and rates hold on Abundant");
    }
    // 4. random weights x random game states: the chance is T exactly whenever something is eligible (2 x 10^6 rolls)
    {
        unsigned rs = 0x365D365Du;
        int v, fails = 0, noneSets = 0, redTotal = 0;
        for (v = 0; v < 40; ++v) {
            unsigned w[WT_N_SUPPLY], s2[WT_N_SUPPLY];
            WtMask ownedW = 0, resident = 0;
            int out, guns, red;
            for (i = 0; i < WT_N_SUPPLY; ++i) w[i] = XorShift(&rs) % 3 ? XorShift(&rs) % 1000 : 0;
            if (v % 8 == 7) memset(w, 0, 9 * sizeof w[0]);  // supplies all 0: weapons only
            w[v % WT_N_SUPPLY] += 1;
            WtApportion(WT_TOTAL, w, WT_N_SUPPLY, s2);
            for (i = 0; i < WT_N_SUPPLY; ++i) {
                if (XorShift(&rs) % 3 == 0) ownedW |= WT_BIT(i);
                if (XorShift(&rs) % 4) resident |= WT_BIT(i);
            }
            ownedW &= weapons, resident &= weapons;
            if (v % 10 == 3) ownedW = weapons;  // every weapon owned
            guns = (int)(XorShift(&rs) % 4), out = v % 5 == 1;
            guns = 3;  // v3.84 RM: the live code passes both guns (bullets always can drop); the draw above keeps the old sequence
            memset(&in, 0, sizeof in);
            in.s = s2, in.tilt = 1, in.owned = guns, in.elig = DropEligOf(s2, guns, ownedW, resident, out, 0, 1);
            noneSets += !in.elig;
            for (cls = 0; cls < DRC_N; ++cls) {
                if (!WRun(1 + v % 3, cls, &in, 10000, 0x400u + (unsigned)(v * 8 + cls), &red, why, sizeof why)) {
                    if (fails++ < 3) printf("      vector %d class %d: %s\n", v, cls, why);
                }
                redTotal += red;
            }
        }
        sprintf_s(b, sizeof b, "weighted: 40 random share vectors x every class x 10^4 keys (random guns / owned / resident / One Weapon, "
                               "some with every weapon owned or supplies at 0): chance T exactly, rates as the model (%d vectors with "
                               "nothing eligible, %d redraws)", noneSets, redTotal);
        Check(!fails && redTotal > 0, b);
    }
    // 5. a user's mix: supplies and weapons, 10^6 keys each: all eligible, every weapon owned, One Weapon (weapons out), no gun
    {
        static const char *const keys[] = { "Drink", "Kit", "Ampoule", "PistolAmmo", "RevolverAmmo", "Sword", "Bat", "Driver",
                                            "SteelPipe", "Pistol", "Iron7", "BugSpray" };
        static const unsigned ratio[] = { 2000, 1000, 500, 800, 700, 300, 1500, 1500, 1000, 1000, 600, 400 };
        static const char *const what[4] = { "all eligible", "every weapon owned", "One Weapon (weapons out)", "no gun" };
        int k, red;
        WShares(s, keys, ratio, 12);
        for (k = 0; k < 4; ++k) {
            const WtMask ownedW = k == 1 ? weapons : 0;
            const int guns = 3;  // v3.84 RM: no gun no longer greys the bullets (k == 3 below checks they stay eligible)
            memset(&in, 0, sizeof in);
            in.s = s, in.tilt = 1, in.owned = guns, in.elig = DropEligOf(s, guns, ownedW, weapons, k == 2, 0, 1), in.rar = g3;  // v3.84 RC: weapons By Share
            ok = WRun(DROP_NORMAL, DRC_STRONG, &in, 1000000, 0x500u + (unsigned)k, &red, why, sizeof why);
            ok &= !(in.elig >> WEntry("Pistol") & 1u);  // never drops, whatever its share
            if (k == 1 || k == 2) ok &= !(in.elig & weapons) && red > 0;
            if (k == 3) ok &= (in.elig >> WEntry("PistolAmmo") & 1u) && (in.elig >> WEntry("RevolverAmmo") & 1u);
            sprintf_s(b, sizeof b, "weighted: a mix of supplies and weapons, strong class, 10^6 keys, %s: %s, %d redrawn", what[k], why, red);
            Check(ok, b);
        }
    }
    // 6. weapon eligibility: every share on the weapons
    {
        unsigned w[WT_N_SUPPLY];
        int seen[WT_N_SUPPLY], k;
        for (i = 0; i < WT_N_SUPPLY; ++i) w[i] = (weapons >> i & 1u) ? 1 : 0;
        WtApportion(WT_TOTAL, w, WT_N_SUPPLY, s);
        for (k = 0; k < 4; ++k) {
            WtMask ownedW = 0, resident = weapons;
            int out = 0, n = 0, bad = 0;
            if (k == 1) ownedW = WT_BIT(WEntry("Bat")) | WT_BIT(WEntry("Driver"));
            if (k == 2) resident &= ~(WT_BIT(WEntry("SteelPipe")) | WT_BIT(WEntry("Knife")) | WT_BIT(WEntry("StunGun")));
            if (k == 3) out = 1;
            memset(&in, 0, sizeof in);
            in.s = s, in.tilt = 1, in.owned = 3, in.elig = DropEligOf(s, 3, ownedW, resident, out, 0, 1), in.rar = g3;  // v3.84 RC: weapons By Share
            memset(seen, 0, sizeof seen);
            for (i = 0; i < 300000; ++i) {
                DropWtOut o2;
                const int item = DropDecideW(DROP_ABUNDANT, DRC_NAMED, WKey((unsigned)i, 0x600u + (unsigned)k), &in, &o2);
                if (item) ++seen[WtItemIndex(item)], ++n;
                else if (o2.outcome == DWO_NONE && k != 3) ++bad;
            }
            for (i = 0; i < WT_N_SUPPLY; ++i) {
                const int may = (weapons >> i & 1u) && !(neverDrop >> i & 1u) && !(ownedW >> i & 1u) && (resident >> i & 1u) && !out;
                if (seen[i] && !may) ++bad;
                if (!seen[i] && may) ++bad;  // (18 weapons x ~ 1/18 of ~ 36000 drops: every allowed one is seen)
            }
            if (k == 3) bad += n != 0;  // One Weapon: nothing eligible, never a drop
            sprintf_s(b, sizeof b, "weapons: only droppable weapons (a pickup script), never owned, only loaded, none in One Weapon games: "
                                   "case %d (%s), %d drops, %d wrong", k, k == 0 ? "all" : k == 1 ? "Bat and Driver owned" : k == 2 ? "Steel Pipe / Knife / Stun Gun not loaded" : "One Weapon Mode Off in a One Weapon game", n, bad);
            Check(!bad, b);
        }
    }
    // 7. nothing eligible: the one case that lowers the chance (the user's own weights)
    {
        static const char *const k1[] = { "Pistol" };
        static const char *const k2[] = { "PistolAmmo", "SilverAmmo" };
        static const unsigned r1[] = { 1 }, r2[] = { 1, 1 };
        int n = 0, none = 0;
        WShares(s, k1, r1, 1);
        memset(&in, 0, sizeof in);
        in.s = s, in.tilt = 1, in.owned = 3, in.elig = DropEligOf(s, 3, 0, weapons, 0, 0, 1);
        for (i = 0; i < 100000; ++i) {
            DropWtOut o2;
            n += DropDecideW(DROP_ABUNDANT, DRC_NAMED, WKey((unsigned)i, 0x700u), &in, &o2) != 0;
            none += o2.outcome == DWO_NONE;
        }
        ok = !in.elig && n == 0 && none > 0;  // v3.84 RM: the Pistol alone still never drops
        WShares(s, k2, r2, 2);
        in.s = s, in.owned = DROP_NEED_REVOLVER, in.elig = DropEligOf(s, DROP_NEED_REVOLVER, 0, weapons, 0, 0, 1);
        for (i = 0, n = 0; i < 100000; ++i) {
            DropWtOut o2;
            n += DropDecideW(DROP_ABUNDANT, DRC_NAMED, WKey((unsigned)i, 0x701u), &in, &o2) != 0;
        }
        ok &= in.elig != 0 && n > 0;  // v3.84 RM: pistol ammo drops without the pistol
        Check(ok, "weighted: nothing eligible (all on the Pistol, which never drops): no drop, outcome 'nothing eligible'; only pistol ammo without the pistol: drops (v3.84 RM)");
    }
    // 8. ClassTilt 0: one stage over the whole list, P(item) = its share of the eligible ones, chance T
    {
        static const char *const keys[] = { "Drink", "Ampoule", "Bat", "PistolAmmo" };
        static const unsigned ratio[] = { 5000, 2000, 2000, 1000 };
        double m[DRW_N];
        int cnt[WT_N_SUPPLY], n = 0, exact = 1;
        float T;
        WShares(s, keys, ratio, 4);
        memset(&in, 0, sizeof in);
        in.s = s, in.tilt = 0, in.owned = DROP_NEED_REVOLVER, in.elig = DropEligOf(s, DROP_NEED_REVOLVER, 0, weapons, 0, 0, 1);
        T = DropWtMasses(DROP_NORMAL, DRC_WEAK, s, NULL, m);
        memset(cnt, 0, sizeof cnt);
        for (i = 0; i < 1000000; ++i) {
            DropWtOut o2;
            const unsigned key = WKey((unsigned)i, 0x800u);
            const int item = DropDecideW(DROP_NORMAL, DRC_WEAK, key, &in, &o2);
            exact &= (item != 0) == (DropU01(key, 12) < T) && o2.path == DWP_FLAT;
            if (item) ++cnt[WtItemIndex(item)], ++n;
        }
        ok = exact && n > 0 && fabs((double)cnt[WEntry("PistolAmmo")] / n - 1.0 / 10) < 0.01 && fabs((double)cnt[WEntry("Drink")] / n - 5.0 / 10) < 0.01 &&
             fabs((double)cnt[WEntry("Ampoule")] / n - 2.0 / 10) < 0.01 && fabs((double)cnt[WEntry("Bat")] / n - 2.0 / 10) < 0.01;
        sprintf_s(b, sizeof b, "ClassTilt 0: chance T exactly, P(item) = share of the eligible (no pistol, v3.84 RM: Drink 5/10, Ampoule 2/10, Bat 2/10, PistolAmmo 1/10 of %d drops)", n);
        Check(ok, b);
    }
    // 9. stronger foes keep leaning to rarer drops; weapons take the same part of the chance for every class
    {
        static const char *const keys[] = { "Drink", "Kit", "Medallion", "Bat" };
        static const unsigned ratio[] = { 6000, 2000, 1000, 1000 };
        double m[DRW_N], rare[DRC_N], wpn[DRC_N];
        float T;
        WShares(s, keys, ratio, 4);
        for (cls = 0; cls < DRC_N; ++cls) {
            T = DropWtMasses(DROP_NORMAL, cls, s, g3, m);  // v3.84 RC: v3.79's allocation (Bat By Share, Medallion Rare)
            rare[cls] = m[DRG_RARE] / T, wpn[cls] = m[DRG_WEAPON] / T;
        }
        ok = rare[DRC_WEAK] < rare[DRC_STRONG] && rare[DRC_STRONG] < rare[DRC_GHOST] && rare[DRC_GHOST] < rare[DRC_WALTER] &&
             rare[DRC_WALTER] < rare[DRC_NAMED];
        for (cls = 0; cls < DRC_N; ++cls) ok &= fabs(wpn[cls] - 0.1) < 1e-6;
        sprintf_s(b, sizeof b, "weighted: the rare group's part grows weak %.4f < strong %.4f < ghost %.4f < Walter %.4f < named %.4f; weapons 10 %% of T for every class",
                  rare[0], rare[1], rare[2], rare[4], rare[3]);
        Check(ok, b);
    }
    Check(DropDecideW(0, DRC_WEAK, 1u, &in, &(DropWtOut){ 0 }) == 0 && DropDecideW(2, DRC_N, 1u, &in, &(DropWtOut){ 0 }) == 0,
          "weighted: level Off or a bad class: nothing");
    // 10. the menu's grey reasons (DropMenuMask's pure part), first reason wins
    {
        unsigned char wy[WT_N_MAX];
        WtMask E = DropMaskOf(0, 0, weapons, 0, 1, 0, 0, wy);  // v3.67 WP367: + noScript 0 (the hook in), pipeOk (ignored at the title)
        ok = E == (all & ~neverDrop) && wy[WEntry("Pistol")] == WTW_NO_TEXT && wy[WEntry("Torch")] == WTW_NO_TEXT && wy[WEntry("Bat")] == 0 &&
             wy[WEntry("PistolAmmo")] == 0 && wy[WEntry("Revolver")] == 0 && wy[WEntry("SteelPipe")] == 0;
        E = DropMaskOf(1, DROP_NEED_REVOLVER, WT_BIT(WEntry("Bat")) | WT_BIT(WEntry("Pistol")), weapons & ~WT_BIT(WEntry("Knife")), 0, 0, 1, wy);
        ok &= wy[WEntry("Pistol")] == WTW_NO_TEXT && wy[WEntry("Bat")] == WTW_OWNED && wy[WEntry("PistolAmmo")] == 0 &&
              wy[WEntry("SilverAmmo")] == 0 && (E >> WEntry("SilverAmmo") & 1u) && (E >> WEntry("PistolAmmo") & 1u) && wy[WEntry("RevolverAmmo")] == 0 && wy[WEntry("Knife")] == WTW_NOT_LOADED &&
              wy[WEntry("Driver")] == 0 && (E >> WEntry("Driver") & 1u) && !(E >> WEntry("Knife") & 1u);
        E = DropMaskOf(1, 0, WT_BIT(WEntry("Bat")), 0, 1, 0, 1, wy);
        ok &= wy[WEntry("Bat")] == WTW_ONE_WEAPON && wy[WEntry("Pistol")] == WTW_NO_TEXT && wy[WEntry("Driver")] == WTW_ONE_WEAPON && wy[WEntry("SteelPipe")] == WTW_ONE_WEAPON &&
              wy[WEntry("RevolverAmmo")] == 0 && (E >> WEntry("RevolverAmmo") & 1u) && wy[WEntry("Drink")] == 0 && !(E & weapons);
        Check(ok, "menu: the title greys only 'never drops' (v3.67: no pickup text for the Pistol / Torch); in a game: never drops, One Weapon, already yours, not loaded (first wins); v3.84 RM: the bullets never grey, gun owned or not");
    }
    // 10b. v3.67 WP367: the five weapons the pickup-script hook answers, the Steel Pipe guard, the hook missing
    {
        unsigned char wy[WT_N_MAX];
        static const char *const kHook[5] = { "Revolver", "Spade", "Axe", "Pickaxe", "Chainsaw" };
        const WtMask res = weapons & ~WT_BIT(WEntry("Spade")) & ~WT_BIT(WEntry("SteelPipe")) & ~WT_BIT(WEntry("Knife")) & ~WT_BIT(WEntry("StunGun"));
        int k;
        WtMask E = DropMaskOf(1, 3, 0, res, 0, 0, 1, wy);  // the hook in, a Subway-like room: wp_model.bin resident, the few-room models not
        ok = 1;
        for (k = 0; k < 5; ++k) ok &= k == 1 ? wy[WEntry(kHook[k])] == WTW_NOT_LOADED && !(E >> WEntry(kHook[k]) & 1u)
                                             : !wy[WEntry(kHook[k])] && (E >> WEntry(kHook[k]) & 1u);
        Check(ok, "v3.67 hook in: the Revolver, Rusty Axe, Pickaxe and Chainsaw may drop (wp_model.bin resident); the Spade only where its model is: 'Its model isn't loaded here.'");
        E = DropMaskOf(1, 3, 0, weapons, 0, 0, 1, wy);
        ok = 1;
        for (k = 0; k < 5; ++k) ok &= !wy[WEntry(kHook[k])] && (E >> WEntry(kHook[k]) & 1u);
        Check(ok, "v3.67 hook in: where the Spade's model is resident it may drop too");
        E = DropMaskOf(1, 3, 0, weapons, 0, WtMaskNoScript(0), 1, wy);
        ok = 1;
        for (k = 0; k < 5; ++k) ok &= wy[WEntry(kHook[k])] == WTW_NEVER_DROPS && !(E >> WEntry(kHook[k]) & 1u);
        E = DropMaskOf(0, 0, 0, 0, 0, WtMaskNoScript(0), 1, wy);
        for (k = 0; k < 5; ++k) ok &= wy[WEntry(kHook[k])] == WTW_NEVER_DROPS;
        Check(ok, "v3.67 hook missing (fail closed): the five are grey 'No pickup script for it.' at the title and in a game");
        E = DropMaskOf(1, 3, 0, weapons, 0, 0, 0, wy);
        ok = wy[WEntry("SteelPipe")] == WTW_PIPE && !(E >> WEntry("SteelPipe") & 1u) && (E >> WEntry("Bat") & 1u) && !wy[WEntry("Knife")];
        E = DropMaskOf(1, 3, WT_BIT(WEntry("SteelPipe")), weapons, 1, 0, 0, wy);
        ok &= wy[WEntry("SteelPipe")] == WTW_PIPE;  // (first reason wins: the guard before One Weapon / owned)
        E = DropMaskOf(1, 3, 0, weapons, 0, 0, 1, wy);
        ok &= !wy[WEntry("SteelPipe")] && (E >> WEntry("SteelPipe") & 1u);
        E = DropMaskOf(1, 3, 0, weapons & ~WT_BIT(WEntry("SteelPipe")), 0, 0, 1, wy);
        ok &= wy[WEntry("SteelPipe")] == WTW_NOT_LOADED;
        E = DropMaskOf(0, 0, 0, 0, 0, 0, 0, wy);
        ok &= !wy[WEntry("SteelPipe")];  // (the title: the guard is a game's)
        Check(ok, "v3.67 Steel Pipe guard: 'Not before the bathroom pipe.' (v3.68 words) while story flag 0x5EB is clear (first), then as before");
        // the draw: 100 % on one weapon -> that weapon, or nothing / another band, never a guarded or unanswered one
        for (k = 0; k < 6; ++k) {
            const char *key = k < 5 ? kHook[k] : "SteelPipe";
            unsigned s1[WT_N_SUPPLY];
            DropWtOut o2;
            int got = 0, other = 0, none = 0, x;
            memset(s1, 0, sizeof s1);
            s1[WEntry(key)] = WT_TOTAL;
            in.s = s1, in.legacy = 0, in.tilt = 1, in.owned = 3, in.elig = DropEligOf(s1, 3, 0, weapons, 0, 0, 1);
            for (x = 0; x < 20000; ++x) {
                const int it = DropDecideW(DROP_NORMAL, DRC_WEAK, (unsigned)x * 2654435761u, &in, &o2);
                got += it == kWtSupply[WEntry(key)].item, other += it && it != kWtSupply[WEntry(key)].item, none += !it;
            }
            ok = got > 0 && !other;
            in.elig = DropEligOf(s1, 3, 0, weapons, 0, k < 5 ? WtMaskNoScript(0) : 0, k < 5 ? 1 : 0);  // unanswered / the guard on
            for (x = 0; x < 20000; ++x) ok &= DropDecideW(DROP_NORMAL, DRC_WEAK, (unsigned)x * 2654435761u, &in, &o2) != kWtSupply[WEntry(key)].item;
            sprintf_s(b, sizeof b, "v3.67 draw: Supply Weights 100 %% %s gives %s (%d of 20000 rolls, nothing else) and never one %s", key,
                      DropItemName(kWtSupply[WEntry(key)].item), got, k < 5 ? "without the hook's script" : "before Room 302's pipe");
            Check(ok, b);
        }
        // One Weapon games (One Weapon Mode Off): every weapon out, the new ones too
        E = DropMaskOf(1, 3, 0, weapons, 1, 0, 1, wy);
        ok = 1;
        for (k = 0; k < 5; ++k) ok &= wy[WEntry(kHook[k])] == WTW_ONE_WEAPON;
        Check(ok && !(E & weapons), "v3.67 One Weapon games with One Weapon Mode Off: the five stay out ('Out in One Weapon games.')");
        E = DropMaskOf(1, 3, WT_BIT(WEntry("Revolver")) | WT_BIT(WEntry("Chainsaw")), weapons, 0, 0, 1, wy);
        Check(wy[WEntry("Revolver")] == WTW_OWNED && wy[WEntry("Chainsaw")] == WTW_OWNED && (E >> WEntry("Axe") & 1u),
              "v3.67: an owned Revolver / Chainsaw never drops ('Already yours.')");
    }
    // 11. G-S6: a story ghost the Randomizer retyped rolls the ghosts' class; Walter keeps his
    {
        int id = 0;
        const unsigned plc = 0x05030004u;  // a placement of stage 5
        ok = DropKindOf3(0x0C, 0, 0, plc, 5, 1, 1, 0, &id) == DRK_TOP && id == DI_CYNTHIA;  // not retyped: as v3.64
        ok &= DropKindOf3(0x0C, 0, 0, plc, 5, 1, 1, 1, &id) == DRK_GHOST && id < 0;
        ok &= DropKindOf3(0x0D, 0, 0, plc, 5, 1, 1, 1, &id) == DRK_GHOST && DropKindOf3(0x0E, 0, 0, plc, 5, 1, 1, 1, &id) == DRK_GHOST &&
              DropKindOf3(0x0F, 0, 0, plc, 5, 1, 1, 1, &id) == DRK_GHOST && id < 0;
        ok &= DropKindOf3(0x0C, 0, 0, plc, 5, 1, 0, 1, &id) == DRK_NONE;                           // GhostDrops=0: as a victim's ghost
        ok &= DropKindOf3(0x10, 0, 0, plc, 5, 1, 1, 1, &id) == DRK_TOP && id == DI_WALTER;        // a random Walter: Walter's class
        ok &= DropKindOf3(0x0C, 1, 0, 0xFFFF0011u, 5, 1, 1, 1, &id) == DRK_GHOST;                 // Victim 13 as before
        ok &= DropKindOf3(0x0C, 0, 0, plc, 6, 1, 1, 1, &id) == DRK_NONE && DropKindOf3(0x0C, 0, 0, 0u, 5, 1, 1, 1, &id) == DRK_NONE &&
              DropKindOf3(0x0C, 0, 0, 0x60000001u, 5, 1, 1, 1, &id) == DRK_NONE;                  // another world / nest / CT extra
        ok &= DropKindOf3(0x0C, 0, 0, EnmCopyId(9, 2, 1), 5, 1, 1, 1, &id) == DRK_TOP_COPY;      // a copy: DropKindOf2's rule
        ok &= DropClassOfTier(DRT_GHOST, -1) == DRC_GHOST;
        Check(ok, "G-S6: a retyped Cynthia / Jasper / Andrew / Richard rolls the ghosts' class (none with GhostDrops=0); a random Walter keeps his; not retyped = v3.64");
    }
    // 12. the marker tier, the model test, the records W-E shares (DESIGN 13.3)
    Check(DropMarkTier(DRT_WEAK, 0x14) == DRT_TOP && DropMarkTier(DRT_GHOST, 0x2D) == DRT_TOP && DropMarkTier(DRT_STRONG, 0x32) == DRT_TOP &&
              DropMarkTier(DRT_WEAK, 0x09) == DRT_WEAK && DropMarkTier(DRT_WEAK, 0x0B) == DRT_STRONG,
          "marker: a weapon drop ranks as rare (never makes way at the lying cap); supplies as v3.64");
    {
        static const int ids[5] = { 0, -1, 1, 0x1C, (int)0xF000F057u };
        int a, c;
        ok = 1;
        for (a = 0; a < 5; ++a)
            for (c = 0; c < 5; ++c) {
                const int model = ids[a], tex = ids[c];
                ok &= DropModelFilesOk(model, tex) == (!(!model || !tex || model == -1 || tex == -1));
            }
        Check(ok, "model: DropModelResident's file test equals v3.64's inline test (0 / -1 ids fail before the resident lookups)");
    }
    {
        unsigned char obtained[0x100];
        memset(obtained, 0, sizeof obtained);
        obtained[0x14] = 1, obtained[0x09] = 1;
        WMakeRec(0x14, DROP_MAGIC, 1);
        ok = DropRecOurs(g_rec) && DropWeaponStale(g_rec, obtained);
        *(short *)(g_rec + 2) = 0;
        ok &= !DropRecOurs(g_rec);                    // inactive and not blinking: not ours (v3.64)
        *(unsigned *)(g_rec + 0x70) = DropAgeWord(1000u, 1);
        ok &= DropRecOurs(g_rec);                     // blinking off: still ours (v3.64)
        WMakeRec(0x15, DROP_MAGIC, 1);
        ok &= DropRecOurs(g_rec) && !DropWeaponStale(g_rec, obtained);  // a weapon not owned stays
        obtained[0x15] = 1;                                              // v3.79 R5: an owned golf club (Driver) is not stale; the Bat (0x14, owned above) still is
        ok &= DropRecOurs(g_rec) && !DropWeaponStale(g_rec, obtained);
        WMakeRec(0x14, DROP_MAGIC, 1);
        ok &= DropWeaponStale(g_rec, obtained);
        {   // the menu / draw mask: an owned club stays eligible, an owned Bat and the Wine Bottle are out
            const int ic = WtItemIndex(0x15), ib = WtItemIndex(0x14), iw = WtItemIndex(0x2D);
            WtMask owned = 0, E;
            unsigned char why[WT_N_MAX];
            int k, nb = 0;
            for (k = 0; k < WT_N_SUPPLY; ++k) nb += (kWtSupply[k].flags & WTF_BREAKABLE) != 0;
            ok &= nb == 12 && ic >= 0 && ib >= 0 && iw >= 0 && (kWtSupply[ic].flags & WTF_BREAKABLE) && !(kWtSupply[iw].flags & WTF_BREAKABLE) &&
                  !(kWtSupply[ib].flags & WTF_BREAKABLE);
            owned = WT_BIT(ib) | WT_BIT(iw);
            E = DropMaskOfL(1, 0, owned, WT_ALL(WT_N_SUPPLY), 0, 0, 1, why, 1, 0x7FFFFFFFFFull);
            ok &= !(E >> ib & 1u) && why[ib] == WTW_OWNED && !(E >> iw & 1u);
            ok &= (E >> ic & 1u) && !why[ic];
        }
        WMakeRec(0x09, DROP_MAGIC, 1);
        ok &= DropRecOurs(g_rec) && !DropWeaponStale(g_rec, obtained);  // a supply drop: never cleared by ownership
        WMakeRec(0x14, 0x5044u, 1);
        ok &= !DropRecOurs(g_rec) && !DropWeaponStale(g_rec, obtained);  // 'PD' with a check word made as ours: not ours
        WMakeRec(0x14, 0x5044u, 0);
        ok &= !DropRecOurs(g_rec) && !DropWeaponStale(g_rec, obtained);  // 'PD' with its own check word: not ours
        WMakeRec(0x14, DROP_MAGIC, 0);
        ok &= !DropRecOurs(g_rec);                    // 'SD' with a wrong check word (a reused slot): not ours
        WMakeRec(0x14, DROP_MAGIC, 1);
        g_rec[0] = 0;
        ok &= !DropRecOurs(g_rec);                    // a free record
        Check(ok, "records: DropRecOurs false for 'PD' records (any check word) and free / reused slots; the owned-weapon clear takes only our weapon drops whose weapon is owned");
    }
    {   // the pool plan / why count PD records (state 1, not ours) as used records, never as ours or in the room
        DropRecView v[DROP_REC_MAX];
        int recycle = 0, fr = 0, inR = 0, ours = 0, rc;
        const int savedN = g_dropPureRecN;
        g_dropPureRecN = 128;
        memset(v, 0, sizeof v);
        for (i = 0; i < 128; ++i) {
            if (i < 100) v[i].state = 1, v[i].active = 1, v[i].stage = 3, v[i].room = 5;  // 100 used: 30 the game's, 70 PD (not ours)
            if (i >= 100 && i < 110) v[i].state = 1, v[i].active = 1, v[i].stage = 3, v[i].room = 5, v[i].ours = 1, v[i].tier = DRT_WEAK, v[i].seq = i, v[i].key = (unsigned)i;
        }
        rc = DropPoolWhy(v, 3, 5, DROP_NORMAL, 0xABCDu, &fr, &inR, &ours);
        ok = fr == 18 && inR == 10 && ours == 10 && rc == DPW_ROOM_CAP && !DropPoolPlan(v, 3, 5, DROP_NORMAL, 0xABCDu, &recycle);
        rc = DropPoolWhy(v, 3, 6, DROP_NORMAL, 0xABCDu, &fr, &inR, &ours);
        ok &= fr == 18 && inR == 0 && ours == 10 && rc == DPW_FITS && DropPoolPlan(v, 3, 6, DROP_NORMAL, 0xABCDu, &recycle) && recycle < 0;
        v[110].state = 1, v[111].state = 1;  // two more PD: 16 free (a new drop needs 17)
        rc = DropPoolWhy(v, 3, 6, DROP_NORMAL, 0xABCDu, &fr, &inR, &ours);
        ok &= fr == 16 && ours == 10 && rc == DPW_RECORDS && !DropPoolPlan(v, 3, 6, DROP_NORMAL, 0xABCDu, &recycle);
        g_dropPureRecN = savedN;
        Check(ok, "pool: PD records count as used (free 18 -> 16 refuses), never in ours (10) or in the room's cap");
    }
}

// ---- v3.67 FIX1 (MODES_AUDIT_367 D1): no weapon drop beside a static pickup of the same weapon. Fake room objects laid
// out as the game's (EventObj 0x50 bytes: +4 task, +0x0C next, +0x22 item, +0x44 unk_44; the task's actor record at
// task+0x41C: +6 type, +0x0C flags bit 0 enabled), x86 as the dll
#define F1_N 12
static unsigned char g_f1Obj[F1_N][0x50], g_f1Task[F1_N][0x420], g_f1Ar[F1_N][0xB0];
static void F1Obj(int i, int item, int type, int enabled, int runtime)
{
    unsigned char *o = g_f1Obj[i], *t = g_f1Task[i], *a = g_f1Ar[i];
    memset(o, 0, 0x50), memset(t, 0, 0x420), memset(a, 0, 0xB0);
    *(unsigned char **)(o + 4) = t;
    *(unsigned char **)(t + 0x41C) = a;
    *(unsigned short *)(a + 6) = (unsigned short)type;
    *(int *)(a + 0x0C) = enabled ? 0x11 : 0x10;  // (other flag bits set: only bit 0 counts)
    *(short *)(o + 0x22) = (short)item;
    *(short *)(o + 0x44) = (short)(runtime ? 1 : 0);
    if (runtime) *(unsigned char **)(o + 0x48) = g_rec;
}
static const unsigned char *F1Link(int n)  // objects 0..n-1 in a list (the last one's next NULL)
{
    int i;
    for (i = 0; i < n; ++i) *(unsigned char **)(g_f1Obj[i] + 0x0C) = i + 1 < n ? g_f1Obj[i + 1] : NULL;
    return n ? g_f1Obj[0] : NULL;
}
static void TestFix1D1(void)
{
    // the 2:1 row's eight weapons (MODES_AUDIT_367 / RESEARCH 2)
    static const int kRow[8] = { 0x11, 0x12, 0x13, 0x2F, 0x30, 0x31, 0x32, 0x35 };
    const WtMask weapons = WtMaskWeapons();
    WtMask m, rowMask = 0;
    char b[300];
    int i, k, ok;
    printf("---- v3.67 FIX1: MODES_AUDIT_367 D1 (a drop beside a static copy of the same weapon)\n");
    for (i = 0; i < 8; ++i) rowMask |= WT_BIT(WtItemIndex(kRow[i]));
    // the walk
    ok = DropStaticWeaponsIn(NULL) == 0 && DropStaticWeaponsIn((const unsigned char *)(size_t)0x1234) == 0;
    F1Obj(0, 0x35, 4, 1, 0);
    ok &= DropStaticWeaponsIn(F1Link(1)) == WT_BIT(WEntry("Chainsaw"));
    Check(ok, "D1 walk: an empty list / a bad head: none; a shown static Chainsaw pickup: the Chainsaw");
    F1Obj(0, 0x35, 4, 0, 0);
    ok = DropStaticWeaponsIn(F1Link(1)) == 0;                                  // taken / hidden (the game's enabled bit clear)
    F1Obj(0, 0x35, 4, 1, 1);
    ok &= DropStaticWeaponsIn(F1Link(1)) == 0;                                 // a run-time pickup (a drop, 'PD', Gum Head): never
    F1Obj(0, 0x35, 7, 1, 0);
    ok &= DropStaticWeaponsIn(F1Link(1)) == 0;                                 // an examine point naming the item: not a pickup
    F1Obj(0, 0x09, 4, 1, 0);
    ok &= DropStaticWeaponsIn(F1Link(1)) == 0;                                 // a supply pickup: never (only weapons)
    F1Obj(0, 0x35, 4, 1, 0);
    *(unsigned char **)(g_f1Task[0] + 0x41C) = NULL;
    ok &= DropStaticWeaponsIn(F1Link(1)) == 0;                                 // no actor record
    *(unsigned char **)(g_f1Obj[0] + 4) = NULL;
    ok &= DropStaticWeaponsIn(F1Link(1)) == 0;                                 // no task
    Check(ok, "D1 walk: never a taken / hidden copy, a run-time pickup, another object kind, a supply item, a broken object");
    // the 2:1 row in game mode 2: 8 shown weapons, a drink, a run-time Axe and a taken Bat among them
    for (i = 0; i < 8; ++i) F1Obj(i, kRow[i], 4, 1, 0);
    F1Obj(8, 0x09, 4, 1, 0), F1Obj(9, 0x30, 4, 1, 1), F1Obj(10, 0x14, 4, 0, 0);
    m = DropStaticWeaponsIn(F1Link(11));
    ok = m == rowMask;
    for (i = 0; i < 8; ++i) F1Obj(i, kRow[i], 4, 0, 0);  // mode 0 / the row taken (bits 11..21) / mode 1 after "take one, all go"
    ok &= DropStaticWeaponsIn(F1Link(11)) == 0;
    for (i = 0; i < 8; ++i) F1Obj(i, kRow[i], 4, i == 7, 0);  // only the Chainsaw left shown
    ok &= DropStaticWeaponsIn(F1Link(11)) == WT_BIT(WEntry("Chainsaw"));
    Check(ok, "D1 walk: the 2:1 row shown (mode 2 / mode 1 On before a take) = its 8 weapons; taken (mode 0, after the take) = none");
    for (i = 0; i < 3; ++i) F1Obj(i, 0x31, 4, 1, 0);
    F1Link(3);
    *(unsigned char **)(g_f1Obj[2] + 0x0C) = g_f1Obj[0];  // a cycle: the guard ends the walk
    Check(DropStaticWeaponsIn(g_f1Obj[0]) == WT_BIT(WEntry("Pickaxe")), "D1 walk: a looped list ends at the guard (512 objects)");
    // the draw: 100 % Chainsaw in 2:1 with the row's Chainsaw shown -> never a Chainsaw; without it -> Chainsaws as before
    {
        unsigned s1[WT_N_SUPPLY];
        DropWtIn in;
        DropWtOut o1, o2;
        int got = 0, gotHere = 0, x;
        memset(s1, 0, sizeof s1);
        memset(&in, 0, sizeof in);
        s1[WEntry("Chainsaw")] = WT_TOTAL;
        in.s = s1, in.tilt = 1, in.owned = 3;
        for (x = 0; x < 20000; ++x) {
            in.elig = DropEligOf(s1, 3, 0, weapons, 0, 0, 1);
            got += DropDecideW(DROP_NORMAL, DRC_WEAK, (unsigned)x * 2654435761u, &in, &o1) == 0x35;
            in.elig = DropEligOf(s1, 3, rowMask, weapons, 0, 0, 1);  // DropSupplyDecide: ownedW |= the room's shown weapons
            gotHere += DropDecideW(DROP_NORMAL, DRC_WEAK, (unsigned)x * 2654435761u, &in, &o2) == 0x35;
        }
        sprintf_s(b, sizeof b, "D1 draw: 100 %% Chainsaw: %d Chainsaws in 20000 rolls elsewhere, %d beside the row's shown Chainsaw", got, gotHere);
        Check(got > 0 && !gotHere, b);
    }
    // every draw that was not a shown weapon is unchanged (other rooms, supply items, other weapons); the legacy path ignores it
    {
        unsigned s2[WT_N_SUPPLY];
        DropWtIn in;
        int x, same = 1, legacySame = 1, chainsaw = 0, nonWeapon = 0;
        for (i = 0; i < WT_N_SUPPLY; ++i) s2[i] = kWtLSupply[i];
        s2[WEntry("Chainsaw")] = 300, s2[WEntry("Axe")] = 300, s2[WEntry("Bat")] = 300;
        memset(&in, 0, sizeof in);
        in.s = s2, in.tilt = 1, in.owned = 3, in.rar = Rar379();  // v3.84 RC: weapons By Share (the shown-weapon rule's own band)
        for (x = 0; x < 200000; ++x) {
            const unsigned key = (unsigned)x * 2654435761u ^ 0x5A5A5A5Au;
            DropWtOut o1, o2;
            int a, c;
            in.legacy = 0, in.rar = Rar379();
            in.elig = DropEligOf(s2, 3, 0, weapons, 0, 0, 1);
            a = DropDecideW(DROP_NORMAL, DRC_STRONG, key, &in, &o1);
            in.elig = DropEligOf(s2, 3, WT_BIT(WEntry("Chainsaw")), weapons, 0, 0, 1);
            c = DropDecideW(DROP_NORMAL, DRC_STRONG, key, &in, &o2);
            chainsaw += c == 0x35;
            if (a && DropGroupOf(a) >= 0) same &= c == a, ++nonWeapon;  // (a weapon roll may pick another weapon of the band)
            in.legacy = 1, in.rar = NULL;  // v3.64's draw never reads elig (and never draws a weapon)
            in.elig = 0;
            a = DropDecideW(DROP_NORMAL, DRC_STRONG, key, &in, &o1);
            in.elig = WT_BIT(WEntry("Chainsaw"));
            legacySame &= DropDecideW(DROP_NORMAL, DRC_STRONG, key, &in, &o2) == a;
        }
        sprintf_s(b, sizeof b, "D1 draw: every supply drop is the same item with the Chainsaw shown (%d compared); "
                               "never a Chainsaw; v3.64's draw identical", nonWeapon);
        Check(same && !chainsaw && legacySame && nonWeapon > 1000, b);
    }
    // the lying drop's end (DropOwnedClear): only our 'SD' weapon drops whose weapon shows as a static pickup in the room
    {
        unsigned char obtained[0x100];
        const WtMask cs = WT_BIT(WEntry("Chainsaw"));
        memset(obtained, 0, sizeof obtained);
        WMakeRec(0x35, DROP_MAGIC, 1);
        ok = DropWeaponTwinned(g_rec, cs) && !DropWeaponTwinned(g_rec, 0) && !DropWeaponTwinned(g_rec, rowMask & ~cs) &&
             !DropWeaponStale(g_rec, obtained);
        *(short *)(g_rec + 2) = 0, *(unsigned *)(g_rec + 0x70) = DropAgeWord(1000u, 1);
        ok &= DropWeaponTwinned(g_rec, cs);                     // blinking off: still ours
        WMakeRec(0x35, 0x5044u, 1);
        ok &= !DropWeaponTwinned(g_rec, cs);                    // W-E's 'PD' record: never
        WMakeRec(0x35, DROP_MAGIC, 0);
        ok &= !DropWeaponTwinned(g_rec, cs);                    // a reused slot: never
        WMakeRec(0x09, DROP_MAGIC, 1);
        ok &= !DropWeaponTwinned(g_rec, WT_ALL(WT_N_SUPPLY));  // a supply drop: never
        for (k = 0; k < 8; ++k) {
            WMakeRec(kRow[k], DROP_MAGIC, 1);
            ok &= DropWeaponTwinned(g_rec, rowMask) && !DropWeaponTwinned(g_rec, rowMask & ~WT_BIT(WtItemIndex(kRow[k])));
        }
        Check(ok, "D1 clear: a lying 'SD' weapon drop with a shown static copy of its weapon ends (blinking too); 'PD', reused "
                  "slots, supply drops and other weapons never");
    }
}

// ---- v3.67 FIX2 (Codex WP367-001): an owned / twinned weapon drop ends at once, whatever the player's distance; it waits
// only while its own pickup event runs. Fake running events laid out as the game's (EventLink 0x0C: +4 next, +8 inst;
// EventInst 0xA0: +0x58 type, +0x5C obj, +0x98 the pickup record), x86 as the dll
static unsigned char g_f2Link[4][0x0C], g_f2Inst[4][0xA0];
static const unsigned char *F2Run(int n, const int *type, unsigned char *const *obj, unsigned char *const *rec)
{
    int i;
    for (i = 0; i < n; ++i) {
        memset(g_f2Link[i], 0, 0x0C), memset(g_f2Inst[i], 0, 0xA0);
        *(unsigned char **)(g_f2Link[i] + 4) = i + 1 < n ? g_f2Link[i + 1] : NULL;
        *(unsigned char **)(g_f2Link[i] + 8) = g_f2Inst[i];
        *(short *)(g_f2Inst[i] + 0x58) = (short)type[i];
        *(unsigned char **)(g_f2Inst[i] + 0x5C) = obj[i];
        *(unsigned char **)(g_f2Inst[i] + 0x98) = rec[i];
    }
    return n ? g_f2Link[0] : NULL;
}
static void TestFix2(void)
{
    unsigned char obtained[0x100], other[0x80];
    const WtMask cs = WT_BIT(WEntry("Chainsaw"));
    const unsigned char *objs, *dropObj, *run;
    float px = 110.0f, pz = -50.0f, dx, dz;  // the player 10 units from the drop (WMakeRec lies at 100, -50)
    int t4[2] = { 4, 4 }, ok, run0;
    unsigned char *o2[2], *r2[2];
    printf("---- v3.67 FIX2: Codex WP367-001 (an owned weapon's drop ends at once; it waits only for its own pickup event)\n");
    memset(obtained, 0, sizeof obtained);
    memset(other, 0, sizeof other);
    // the 2:1 room: the row's Chainsaw (static, shown) and our Chainsaw drop's object (run-time, record g_rec)
    WMakeRec(0x35, DROP_MAGIC, 1);
    dx = *(const float *)(g_rec + 0x10) - px, dz = *(const float *)(g_rec + 0x18) - pz;
    F1Obj(0, 0x35, 4, 1, 0), F1Obj(1, 0x35, 4, 1, 1);
    objs = F1Link(2);
    dropObj = DropRecObjIn(objs, g_rec);
    ok = dropObj == g_f1Obj[1] && DropRecObjIn(objs, other) == NULL && DropRecObjIn(NULL, g_rec) == NULL;
    Check(ok, "FIX2: the drop's room object is found by its record (+0x48, run-time objects only); none for another record");
    // 1. the static copy shown, nobody taking anything: the drop goes at once (FIX1's twin), the player 10 units away
    run0 = DropEventRunsOn(NULL, dropObj, g_rec);
    ok = dx * dx + dz * dz < 300.0f * 300.0f && !run0 &&
         DropOwnedClearDecide(g_rec, obtained, DropStaticWeaponsIn(objs), 1, run0) == DOC_TWIN;
    // 2. the player takes the row Chainsaw (its event runs: obj = the static object, no record): GIVE sets the obtained byte;
    //    the drop is not that event's: it goes at once, within 300, while the static copy's prompt is still up
    o2[0] = g_f1Obj[0], r2[0] = NULL;
    run = F2Run(1, t4, o2, r2);
    obtained[0x35] = 1;
    run0 = DropEventRunsOn(run, dropObj, g_rec);
    ok &= !run0 && DropOwnedClearDecide(g_rec, obtained, DropStaticWeaponsIn(objs), 1, run0) == DOC_OWNED;
    ok &= DropOwnedClearDecide(g_rec, obtained, 0, 1, run0) == DOC_OWNED;  // (the row copy hidden now: still owned)
    // ... and once ended it can no longer be collected: not ours, not active (0x4CF120 disables its object), the record free
    DropRecClearFields(g_rec);
    ok &= !DropRecOurs(g_rec) && g_rec[0] == 0 && *(const short *)(g_rec + 2) == 0 &&
          DropOwnedClearDecide(g_rec, obtained, cs, 1, 0) == DOC_KEEP;
    Check(ok, "FIX2 regression: player within 300 (10 units), the row Chainsaw taken: the drop ends on the first tick (during the "
              "row's own prompt), then is no longer ours / active / collectable");
    // 3. the drop's own prompt is open (its event: obj = its object, record = g_rec): it waits, whatever the distance
    WMakeRec(0x35, DROP_MAGIC, 1);
    o2[0] = (unsigned char *)dropObj, r2[0] = g_rec;
    run = F2Run(1, t4, o2, r2);
    ok = DropEventRunsOn(run, dropObj, g_rec) && DropOwnedClearDecide(g_rec, obtained, cs, 1, 1) == DOC_WAIT;
    o2[0] = NULL;  // (found by its record alone: an object the list no longer holds)
    run = F2Run(1, t4, o2, r2);
    ok &= DropEventRunsOn(run, NULL, g_rec);
    o2[0] = g_f1Obj[0], r2[0] = NULL, o2[1] = (unsigned char *)dropObj, r2[1] = g_rec;  // second in the list
    run = F2Run(2, t4, o2, r2);
    ok &= DropEventRunsOn(run, dropObj, g_rec);
    //    answered No: the event ends (the list empties): the drop goes on the next tick
    ok &= !DropEventRunsOn(NULL, dropObj, g_rec) && DropOwnedClearDecide(g_rec, obtained, cs, 1, 0) == DOC_OWNED;
    //    answered Yes: the event's own ItemPickupEventTake clears the record: nothing left for us (no second destroy)
    DropRecClearFields(g_rec);
    ok &= DropOwnedClearDecide(g_rec, obtained, cs, 1, 0) == DOC_KEEP;
    Check(ok, "FIX2: its own prompt open = it waits (found by object or record, anywhere in the running list); a No = it goes "
              "the next tick; a Yes = the event's own take cleared it (we never touch it)");
    // 4. what never waits / never changes: another type's event naming the record at +0x98 (a 0x60-byte instance), another
    //    room's drop (no object: ends at once as before), supply drops, other weapons, 'PD' records, a weapon not owned
    {
        int t9[1] = { 9 };
        WMakeRec(0x35, DROP_MAGIC, 1);
        o2[0] = NULL, r2[0] = g_rec;
        run = F2Run(1, t9, o2, r2);
        ok = !DropEventRunsOn(run, dropObj, g_rec);  // (type 9 naming the record at +0x98: no)
        ok &= DropOwnedClearDecide(g_rec, obtained, 0, 0, 1) == DOC_OWNED;     // not here: never waits
        WMakeRec(0x09, DROP_MAGIC, 1);
        obtained[0x09] = 1;
        ok &= DropOwnedClearDecide(g_rec, obtained, WT_ALL(WT_N_SUPPLY), 1, 0) == DOC_KEEP;  // a supply drop: kept (its fade keeps 300)
        WMakeRec(0x30, DROP_MAGIC, 1);
        ok &= DropOwnedClearDecide(g_rec, obtained, cs, 1, 0) == DOC_KEEP;     // an Axe drop: not owned, no Axe shown
        WMakeRec(0x35, 0x5044u, 1);
        ok &= DropOwnedClearDecide(g_rec, obtained, cs, 1, 0) == DOC_KEEP;     // W-E's 'PD' Chainsaw: never ours
        obtained[0x35] = 0;
        WMakeRec(0x35, DROP_MAGIC, 1);
        ok &= DropOwnedClearDecide(g_rec, obtained, 0, 1, 0) == DOC_KEEP;      // not owned, no copy shown: it stays
        o2[0] = g_f1Obj[0], r2[0] = NULL, o2[1] = g_f1Obj[0], r2[1] = NULL;
        run = F2Run(2, t4, o2, r2);
        *(unsigned char **)(g_f2Link[1] + 4) = g_f2Link[0];                       // a looped running list: the guard ends it
        ok &= !DropEventRunsOn(run, dropObj, g_rec);
        Check(ok, "FIX2: never waits for another event type, another room or a looped list; supply drops, other weapons, 'PD' and "
                  "unowned weapons are kept as before");
    }
}

#include "hersout.h"
int main(void)
{
    const int hersOut = (HersOut(), 1);  // v3.105.0 EILEEN WPN
    char b[256];
    int i;
    TestWeights365();  // v3.65 RZ365D
    TestFix1D1();      // v3.67 FIX1 (MODES_AUDIT_367 D1)
    TestFix2();        // v3.67 FIX2 (Codex WP367-001)
    TestLevels338();  // v3.38 DR338
    TestLives();  // v3.33 EN333
    TestGhosts335();  // v3.35 GH335
    // ---- gauge and tiers
    for (i = 0; i < (int)(sizeof kRows / sizeof kRows[0]); ++i) {
        const float g = DropGauge(kRows[i].hp, kRows[i].dmg);
        sprintf(b, "gauge: %s %.0f + %.0f -> %.1f %s", kRows[i].name, kRows[i].hp, kRows[i].dmg, g, kDropTierName[kRows[i].tier]);
        Check(DropIsMortalType(kRows[i].type) && DropTierOfGauge(g) == kRows[i].tier, b);
    }
    Check(!DropIsMortalType(2) && !DropIsMortalType(4) && !DropIsMortalType(1) && !DropIsMortalType(0x12),
          "types: Whitestool / Toadstool, the hanging figure and the helpers never drop");
    for (i = 0x0B; i <= 0x11; ++i)
        if (DropIsMortalType(i)) break;
    Check(i == 0x12, "types: ghosts 0x0B-0x0F / 0x11 and Walter 0x10 are not mortal");
    // ---- the top level
    Check(DropTopIdent(0x0C, 0, 0) == DI_CYNTHIA && DropTopIdent(0x0C, 1, 0) < 0, "top: Cynthia = 0x0C v0; Victim 13 (v1) not");
    Check(DropTopIdent(0x0D, 0, 0) == DI_JASPER && DropTopIdent(0x0D, 1, 0) < 0, "top: Jasper 0x0D v0; Victim 04 (v1) not (the user)");
    Check(DropTopIdent(0x0E, 0, 0) == DI_ANDREW && DropTopIdent(0x0F, 0, 0) == DI_RICHARD, "top: Andrew 0x0E, Richard 0x0F");
    Check(DropTopIdent(0x11, 0, 0) < 0 && DropTopIdent(0x0B, 0, 0) < 0 && DropTopIdent(0x0B, 3, 0) < 0,
          "top: the Patient and the other victims' ghosts are not top level");
    Check(DropTopIdent(0x10, 0, 0) == DI_WALTER && DropTopIdent(0x10, 0, 6) == DI_WALTER && DropTopIdent(0x10, 0, 7) < 0 &&
              DropTopIdent(0x10, 1, 8) < 0, "top: the stalker Walter yes; the Conjoined Bodies (7) and the final Walter (8) no");
    Check(DropTopIdent(0x03, 0, 0) < 0 && DropTopIdent(0x08, 1, 0) < 0, "top: monsters are never top level");
    Check(DropPlayerAttack(0x02) && DropPlayerAttack(0x08) && DropPlayerAttack(0x33) && DropPlayerAttack(0x48) &&
              !DropPlayerAttack(0x49) && !DropPlayerAttack(0x56) && !DropPlayerAttack(0x68) && !DropPlayerAttack(0) &&
              !DropPlayerAttack(-1), "credit: Henry / Eileen / Death Presence ids 02-48 yes; monsters' and Walter's no");
    // ---- rolls: determinism and rates
    {
        const unsigned k1 = DropKeyKill(2, 0x02020001u, 0x0A, 0), k2 = DropKeyKill(2, 0x82020001u, 0x0A, 0);
        const unsigned k3 = DropKeyKill(3, 0x02020001u, 0x0A, 0), k4 = DropKeyKill(2, 0x02020002u, 0x0A, 0);
        int same = 1, j;
        for (j = 0; j < 1000; ++j) same &= DropDecide(DROP_NORMAL, DRT_STRONG, k1, 3) == DropDecide(DROP_NORMAL, DRT_STRONG, k1, 3);
        Check(same, "roll: the same kill gives the same item every time (a reload replays it)");
        Check(k1 != k2 && k1 != k3 && k1 != k4, "roll: the second visit (bit 31), another world, another placement: other keys");
        Check(DropKeyTop(DI_CYNTHIA, 2, 1, 0) != DropKeyTop(DI_CYNTHIA, 5, 1, 0) && DropKeyTop(DI_CYNTHIA, 5, 1, 0) != DropKeyTop(DI_JASPER, 5, 1, 0) &&
                  DropKeyTop(DI_CYNTHIA, 5, 1, 0) != DropKeyTop(DI_CYNTHIA, 5, 1, 1) && DropKeyTop(DI_CYNTHIA, 5, 1, 3) == DropKeyTop(DI_CYNTHIA, 5, 1, 3),
              "roll: a top-level down has its own key (identity, world, visit, the saved down count)");
        Check(DropDecide(0, DRT_STRONG, k1, 3) == 0 && DropDecide(0, DRT_TOP, k1, 3) == 0, "roll: Off never drops");
    }
    {
        // v3.38 DR338c: every class gives any item 12 % x the level's factor; the groups' share of the drops by class
        static const struct { int level, tier; double rate, tol; const char *what; } kRate[] = {
            { DROP_NORMAL, DRT_WEAK, 0.25, 0.006, "Normal weak: 25 %" },
            { DROP_NORMAL, DRT_STRONG, 0.25, 0.006, "Normal strong: 25 %" },
            { DROP_NORMAL, DRT_TOP, 0.25, 0.006, "Normal named ghost: 25 %" },
            { DROP_ABUNDANT, DRT_WEAK, 0.5, 0.006, "Abundant weak: 50 %" },
            { DROP_ABUNDANT, DRT_STRONG, 0.5, 0.006, "Abundant strong: 50 %" },
            { DROP_ABUNDANT, DRT_TOP, 0.5, 0.006, "Abundant named ghost: 50 %" },
            { DROP_RARE, DRT_WEAK, 0.125, 0.005, "Rare weak: 12.5 %" },
            { DROP_RARE, DRT_STRONG, 0.125, 0.005, "Rare strong: 12.5 %" },
            { DROP_RARE, DRT_TOP, 0.125, 0.005, "Rare named ghost: 12.5 %" },
        };
        int counts[16], k;
        for (k = 0; k < (int)(sizeof kRate / sizeof kRate[0]); ++k) {
            const int n = 200000, d = RunKills(kRate[k].level, kRate[k].tier, 3, 11u * (unsigned)k, n, counts);
            const int cls = DropClassOfTier(kRate[k].tier, -1);
            const double gr = (double)(counts[8] + counts[0xA] + counts[3] + counts[5]) / d, gu = (double)(counts[0xB] + counts[4]) / d;
            const double wr = DropClassChanceV64(kRate[k].level, cls, DRG_RARE) / DropClassAny(kRate[k].level, cls);
            const double wu = DropClassChanceV64(kRate[k].level, cls, DRG_UNCOMMON) / DropClassAny(kRate[k].level, cls);
            sprintf(b, "rate: %s (%.2f %% of %d kills; of the drops %.2f %% uncommon (expected %.2f), %.2f %% rare (expected %.2f))",
                    kRate[k].what, 100.0 * d / n, n, 100.0 * gu, 100.0 * wu, 100.0 * gr, 100.0 * wr);
            Check(fabs((double)d / n - kRate[k].rate) < kRate[k].tol && fabs(gu - wu) < 0.02 && fabs(gr - wr) < 0.015 &&
                      !counts[6] && !counts[7] && !counts[0xC], b);
        }
    }
    {
        int j, mono = 1, n1 = 0;
        for (j = 0; j < 100000; ++j) {
            const unsigned key = DropKeyKill(4, 0x04000000u + (unsigned)j, 8, 1);
            const int a = DropDecide(DROP_NORMAL, DRT_STRONG, key, 3), c = DropDecide(DROP_ABUNDANT, DRT_STRONG, key, 3);
            if (a) ++n1, mono &= c != 0;
            mono &= !DropDecide(DROP_NORMAL, DRT_TOP, key, 3) || DropDecide(DROP_ABUNDANT, DRT_TOP, key, 3);
            mono &= (!DropDecide(DROP_RARE, DRT_STRONG, key, 3) || a) && (!DropDecide(DROP_RARE, DRT_WEAK, key, 3) || DropDecide(DROP_NORMAL, DRT_WEAK, key, 3)) &&
                    (!DropDecide(DROP_RARE, DRT_TOP, key, 3) || DropDecide(DROP_NORMAL, DRT_TOP, key, 3));  // v3.38 DR338
        }
        Check(mono && n1 > 0, "roll: every Rare drop is a Normal drop, every Normal drop an Abundant one (the thresholds only grow)");
    }
    {
        int counts[16], d;
        d = RunKills(DROP_ABUNDANT, DRT_STRONG, 0, 5u, 100000, counts);
        Check(d > 0 && !counts[1] && !counts[2] && !counts[3], "guns: no bullets at all before a gun is owned");
        d = RunKills(DROP_ABUNDANT, DRT_STRONG, DROP_NEED_PISTOL, 6u, 100000, counts);
        Check(d > 0 && counts[1] && counts[3] && !counts[2], "guns: with the pistol only: pistol and silver bullets, no revolver ones");
        d = RunKills(DROP_ABUNDANT, DRT_STRONG, DROP_NEED_REVOLVER, 7u, 100000, counts);
        Check(d > 0 && counts[2] && !counts[1] && !counts[3], "guns: with the revolver only: revolver bullets only");
        Check(DropPick(kDropCommon, 3, 0.999f, 0) == 9 && DropPick(kDropCommon, 3, 0.0f, 3) == 9 && DropPick(kDropCommon, 3, 0.999f, 3) == 2,
              "items: the pick covers its whole range (ends included)");
    }
    // ---- the ledger
    {
        DropLedger L;
        int j, given = 0;
        memset(&L, 0, sizeof L);
        Check(DropLedgerAllowed(&L, DROP_NORMAL, DRT_TOP, 5, 1, DI_JASPER), "ledger: a top-level being may give a drop");
        DropLedgerCommit(&L, DRT_TOP, 5, 1, DI_JASPER);
        Check(DropLedgerAllowed(&L, DROP_NORMAL, DRT_TOP, 5, 1, DI_JASPER) && DropLedgerAllowed(&L, DROP_ABUNDANT, DRT_TOP, 3, 1, DI_JASPER),
              "ledger: and another at its next full down (no once-per-game / per-world limit)");
        Check(DropLedgerNextDown(&L) == 0 && DropLedgerNextDown(&L) == 1 && L.b[0] == 2, "ledger: byte 0 counts the top-level downs");
        L.b[0] = 0;
        for (j = 0; j < 40; ++j)
            if (DropLedgerAllowed(&L, DROP_NORMAL, DRT_WEAK, 3, 0, -1)) DropLedgerCommit(&L, DRT_WEAK, 3, 0, -1), ++given;
        Check(given == 8 && DropLedgerCount(&L, 3, 0) == 8 && DropLedgerCount(&L, 3, 1) == 0,
              "ledger: Normal gives at most 8 drops in a world visit");
        Check(DropLedgerAllowed(&L, DROP_NORMAL, DRT_WEAK, 3, 1, -1), "ledger: the second visit has its own budget");
        Check(DropLedgerAllowed(&L, DROP_ABUNDANT, DRT_STRONG, 3, 0, -1) && !DropLedgerAllowed(&L, DROP_RARE, DRT_STRONG, 3, 0, -1),
              "ledger: Abundant allows 15 a world visit, Rare 4 (v3.38 DR338; DropAge=0 only)");
        Check(DropLedgerAllowed(&L, DROP_NORMAL, DRT_WEAK, 4, 0, -1), "ledger: the budget is per world");
        Check(!DropLedgerAllowed(&L, DROP_NORMAL, DRT_WEAK, 1, 0, -1) && !DropLedgerAllowed(&L, DROP_NORMAL, DRT_WEAK, 9, 0, -1) &&
                  !DropLedgerAllowed(&L, DROP_NORMAL, DRT_TOP, 10, 0, DI_WALTER) && !DropLedgerAllowed(&L, 0, DRT_WEAK, 3, 1, -1) &&
                  !DropLedgerAllowed(&L, DROP_NORMAL, DRT_TOP, 5, 0, -1),
              "ledger: never in Room 302 (1 / 10), the final stages (9+), or Off");
        for (j = 0; j < 300; ++j) DropLedgerCommit(&L, DRT_WEAK, 8, 1, -1);
        Check(DropLedgerCount(&L, 8, 1) == 15 && DropLedgerCount(&L, 8, 0) == 0 && !(L.b[0] & 0xC0),
              "ledger: the nibble saturates at 15 and touches nothing else");
    }
    // ---- the tracker
    {
        static DropTable T;
        DropTrack *e;
        int ev, j, kills = 0;
        const void *task = (const void *)0x11B6450, *work = (const void *)0x2000000;
        memset(&T, 0, sizeof T);
        DropTableReset(&T);
        // (a) a monster killed by the player
        for (j = 0; j < 10; ++j) {
            ++T.tick;
            e = DropTrackGet(&T, task, work, 0x02020001u);
            ev = DropObserve(&T, e, j < 5 ? 2 : 0x0B, j < 5 ? 50.0f : -3.0f, 0x16, 0);
            kills += ev == DRE_KILL;
        }
        Check(kills == 1, "tracker: a kill by the player fires once (staying dead fires no more)");
        // (b) the same being after a reset (a load / room change): seen dead first: never
        DropTableReset(&T);
        for (j = 0, kills = 0; j < 10; ++j) {
            ++T.tick;
            e = DropTrackGet(&T, task, work, 0x02020001u);
            kills += DropObserve(&T, e, 0x0B, 0.0f, 0x16, 0) != 0;
        }
        Check(kills == 0, "tracker: a monster restored dead never fires");
        // (c) killed by a monster's attack (Walter's bullets, a monster brawl): no credit
        DropTableReset(&T);
        for (j = 0, kills = 0; j < 10; ++j) {
            ++T.tick;
            e = DropTrackGet(&T, task, work, 0x02020002u);
            kills += DropObserve(&T, e, j < 5 ? 3 : 0x0B, j < 5 ? 10.0f : 0.0f, 0x69, 0) != 0;
        }
        Check(kills == 0, "tracker: a death by a non-player attack never fires");
        // (d) a gap between alive and dead (a tick without gameplay: the table is reset)
        DropTableReset(&T);
        ++T.tick;
        e = DropTrackGet(&T, task, work, 0x02020003u);
        DropObserve(&T, e, 2, 30.0f, 0x16, 0);
        DropTableReset(&T);
        ++T.tick;
        e = DropTrackGet(&T, task, work, 0x02020003u);
        ev = DropObserve(&T, e, 0x0B, 0.0f, 0x16, 0);
        ++T.tick;
        e = DropTrackGet(&T, task, work, 0x02020003u);
        ev |= DropObserve(&T, e, 0x0B, 0.0f, 0x16, 0);
        Check(!ev, "tracker: a death across a gap (load, menu, room change) never fires");
        // (e) a downed (class 9) monster finished by a stomp fires
        DropTableReset(&T);
        for (j = 0, kills = 0; j < 6; ++j) {
            ++T.tick;
            e = DropTrackGet(&T, task, work, 0x02020004u);
            kills += DropObserve(&T, e, j < 3 ? 9 : 0x0B, j < 3 ? 20.0f : 0.0f, 0x30, 0) == DRE_KILL;
        }
        Check(kills == 1, "tracker: a downed monster finished by a stomp fires once");
        // (f) a ghost: staggered (HP left) no; HP 0 down yes; up and down again no
        DropTableReset(&T);
        {
            static const struct { int cls; float hp; } kSeq[] = { { 2, 600 }, { 9, 120 }, { 9, 120 }, { 2, 120 }, { 0x0A, 0 },
                                                                   { 9, 0 }, { 9, 0 }, { 2, 150 }, { 0x0A, 0 }, { 9, 0 } };
            int downs = 0, firstAt = -1;
            for (j = 0; j < (int)(sizeof kSeq / sizeof kSeq[0]); ++j) {
                ++T.tick;
                e = DropTrackGet(&T, task, work, 0xFFFF0002u);
                ev = DropObserve(&T, e, kSeq[j].cls, kSeq[j].hp, 0, 1);
                if (ev == DRE_DOWN) ++downs, firstAt = firstAt < 0 ? j : firstAt;
            }
            Check(downs == 2 && firstAt == 4, "tracker: a top-level ghost fires on every full down (HP 0), once each, not on a stagger");
        }
        // (f2) hit / healed while lying: the down episode holds until the class leaves 9 / 0x0A
        DropTableReset(&T);
        {
            static const struct { int cls; float hp; } kSeq[] = { { 2, 300 }, { 0x0A, 0 }, { 9, 5 }, { 9, 0 }, { 9, 12 }, { 0x0A, 0 }, { 2, 100 } };
            int downs = 0;
            for (j = 0; j < (int)(sizeof kSeq / sizeof kSeq[0]); ++j) {
                ++T.tick;
                e = DropTrackGet(&T, task, work, 0xFFFF0004u);
                downs += DropObserve(&T, e, kSeq[j].cls, kSeq[j].hp, 0, 1) == DRE_DOWN;
            }
            Check(downs == 1, "tracker: never more than one roll per down (HP changes while lying do not count)");
        }
        // (g) a ghost restored downed: no; after it rises and is downed again by the player: yes
        DropTableReset(&T);
        {
            static const struct { int cls; float hp; } kSeq[] = { { 9, 0 }, { 9, 0 }, { 9, 0 }, { 1, 300 }, { 0x0A, 0 } };
            int downs = 0, at = -1;
            for (j = 0; j < (int)(sizeof kSeq / sizeof kSeq[0]); ++j) {
                ++T.tick;
                e = DropTrackGet(&T, task, work, 0xFFFF0003u);
                if (DropObserve(&T, e, kSeq[j].cls, kSeq[j].hp, 0, 1) == DRE_DOWN) ++downs, at = j;
            }
            Check(downs == 1 && at == 4, "tracker: a ghost restored downed does not fire until it rises and falls again");
        }
        // (h) 96 beings at once each get their own entry; a 97th has none (no event, no crash)
        DropTableReset(&T);
        ++T.tick;
        for (j = 0, kills = 0; j < DROP_TRACK_MAX; ++j) kills += DropTrackGet(&T, (const char *)task + j, work, 1u) != NULL;
        Check(kills == DROP_TRACK_MAX && DropTrackGet(&T, (const char *)task + 500, work, 1u) == NULL,
              "tracker: 96 entries a tick, a 97th gets none");
    }
    // ---- a reload replays the same drops (pure model of a save / quick load)
    {
        static DropTable T;
        DropLedger L, saved;
        int run, j, items[2][64], n[2];
        memset(&L, 0, sizeof L);
        for (j = 0; j < 4; ++j) DropLedgerCommit(&L, DRT_WEAK, 5, 1, -1);  // drops before the save
        saved = L;
        for (run = 0; run < 2; ++run) {
            L = saved;  // the load restores the ledger with the rest of the enemy manager block
            memset(&T, 0, sizeof T);
            DropTableReset(&T);
            n[run] = 0;
            for (j = 0; j < 64; ++j) {  // 64 kills after the save, in the same order or not: per kill the same
                const unsigned id = 0x05030001u + (unsigned)((j * 37 + run * 11) % 64);
                const int tier = (id & 3) ? DRT_WEAK : DRT_STRONG;
                const int item = DropDecide(DROP_NORMAL, tier, DropKeyKill(5, id, (id & 3) ? 0x0A : 7, 0), 3);
                items[run][id - 0x05030001u] = item && DropLedgerAllowed(&L, DROP_NORMAL, tier, 5, 1, -1) ? item : 0;
                if (items[run][id - 0x05030001u]) DropLedgerCommit(&L, tier, 5, 1, -1), ++n[run];
            }
        }
        Check(n[0] > 0 && n[0] <= 4 && n[0] == n[1], "reload: the drops after a load follow the saved world budget");
        {
            int same = 1, k = 0;
            for (j = 0; j < 64; ++j) {
                const unsigned id = 0x05030001u + (unsigned)j;
                const int tier = (id & 3) ? DRT_WEAK : DRT_STRONG;
                const int item = DropDecide(DROP_NORMAL, tier, DropKeyKill(5, id, (id & 3) ? 0x0A : 7, 0), 3);
                if (items[0][j]) same &= items[0][j] == item, ++k;
                if (items[1][j]) same &= items[1][j] == item;
            }
            Check(same && k > 0, "reload: every kill's item is the kill's own (never re-rolled)");
        }
    }
    // ---- the pool plan
    {
        DropRecView v[DROP_REC_MAX];  // v3.37 MN337: DROP_REC_N is the test pool size now
        int recycle, j;
        memset(v, 0, sizeof v);
        Check(DropPoolPlan(v, 3, 5, DROP_NORMAL, 77u, &recycle) && recycle < 0, "pool: an empty pool: spawn, nothing recycled");
        for (j = 0; j < 17; ++j) v[j].state = 1, v[j].active = 1;  // 17 of the game's: 15 free
        Check(!DropPoolPlan(v, 3, 5, DROP_NORMAL, 77u, &recycle), "pool: fewer than 16 free records: no drop (the game's Swords / returns first)");
        memset(v, 0, sizeof v);
        for (j = 0; j < 16; ++j) v[j].state = 1, v[j].active = 1;  // REV329-DROPS-001: exactly 16 free: a drop would leave 15
        Check(!DropPoolPlan(v, 3, 5, DROP_NORMAL, 77u, &recycle), "pool: exactly 16 free records: no new drop (16 always stay free)");
        memset(v, 0, sizeof v);
        for (j = 0; j < 15; ++j) v[j].state = 1, v[j].active = 1;  // 17 free: the drop leaves 16
        Check(DropPoolPlan(v, 3, 5, DROP_NORMAL, 77u, &recycle) && recycle < 0, "pool: 17 free records: a drop (leaves 16 free)");
        memset(v, 0, sizeof v);
        for (j = 0; j < kDropRates[DROP_NORMAL].roomCap; ++j) v[j].state = 1, v[j].active = 1, v[j].ours = 1, v[j].stage = 3, v[j].room = 5, v[j].tier = DRT_WEAK, v[j].key = 10u + j;
        Check(kDropRates[DROP_RARE].roomCap == 10 && kDropRates[DROP_NORMAL].roomCap == 10 && kDropRates[DROP_ABUNDANT].roomCap == 10 &&
                  !DropPoolPlan(v, 3, 5, DROP_NORMAL, 77u, &recycle) && !DropPoolPlan(v, 3, 5, DROP_RARE, 77u, &recycle),
              "pool: 10 of ours in this room (v3.37 MN337: was 4): no more here");
        Check(DropPoolPlan(v, 3, 6, DROP_NORMAL, 77u, &recycle) && recycle < 0, "pool: the next room may get one");
        Check(!DropPoolPlan(v, 3, 6, DROP_NORMAL, 11u, &recycle), "pool: never a second drop of the same kill while the first lies");
        memset(v, 0, sizeof v);
        g_dropPureRecN = 128;  // v3.37 MN337: the cap of 64 lying needs the moved pool (128 records)
        memset(v, 0, sizeof v);
        for (j = 0; j < 64; ++j) {  // v3.37 MN337: the cap is 64 (v3.35: 10)
            v[j].state = 1, v[j].active = 1, v[j].ours = 1, v[j].stage = 2, v[j].room = j % 9, v[j].key = 200u + j, v[j].seq = 10 + j;
            v[j].tier = j == 0 ? DRT_TOP : j == 1 ? DRT_STRONG : DRT_WEAK;
        }
        v[4].seq = 3;  // the oldest weak one
        Check(kDropRates[DROP_RARE].lyingCap == 64 && kDropRates[DROP_NORMAL].lyingCap == 64 && kDropRates[DROP_ABUNDANT].lyingCap == 64 &&
                  DropPoolPlan(v, 2, 20, DROP_NORMAL, 77u, &recycle) && recycle == 4,
              "pool: at the cap (64 lying, v3.37 MN337): the oldest common drop elsewhere makes way");
        v[5].tier = DRT_GHOST, v[5].seq = 1;  // v3.35 GH335: a ghost drop (a common item) is as cheap as a weak one
        Check(DropPoolPlan(v, 2, 20, DROP_NORMAL, 77u, &recycle) && recycle == 5, "pool: a ghost's drop ranks as a weak one (the oldest of them makes way)");
        for (j = 2; j < 64; ++j) v[j].tier = DRT_TOP;
        Check(DropPoolPlan(v, 2, 20, DROP_NORMAL, 77u, &recycle) && recycle == 1, "pool: then the uncommon one; a rare drop never");
        v[1].tier = DRT_TOP;
        Check(!DropPoolPlan(v, 2, 20, DROP_NORMAL, 77u, &recycle), "pool: only rare drops lying at the cap: no new drop");
        Check(!DropPoolPlan(v, 2, 20, DROP_ABUNDANT, 77u, &recycle) && !DropPoolPlan(v, 2, 20, DROP_RARE, 77u, &recycle),
              "pool: Abundant and Rare have the same cap (64)");
        v[63].state = 0, v[63].active = 0, v[63].ours = 0;
        Check(DropPoolPlan(v, 2, 20, DROP_ABUNDANT, 77u, &recycle) && recycle < 0, "pool: one fewer lying (faded away): a new drop fits");
        v[0].active = 0;  // taken by the player (PickupRecordClear: state / active 0): not counted
        v[0].state = 0;
        Check(DropPoolPlan(v, 2, 9, DROP_NORMAL, 200u, &recycle), "pool: a taken drop no longer blocks its key");
        g_dropPureRecN = 32;
    }
    TestCaps337();  // v3.37 MN337
    // ---- v3.33 MERGE: the refusal's reason (DropPoolWhy) agrees with DropPoolPlan and names the cause
    {
        DropRecView v[DROP_REC_MAX];  // v3.37 MN337: DROP_REC_N is the test pool size now
        int recycle, j, n, fr, inR, ours, bad = 0, seen[6] = { 0 };
        unsigned s = 12345u;
        memset(v, 0, sizeof v);
        for (j = 0; j < 10; ++j) v[j].state = 1, v[j].active = 1, v[j].ours = 1, v[j].stage = 3, v[j].room = 2, v[j].tier = DRT_WEAK, v[j].key = 10u + j;
        Check(DropPoolWhy(v, 3, 2, DROP_ABUNDANT, 77u, &fr, &inR, &ours) == DPW_ROOM_CAP && fr == 22 && inR == 10,
              "pool why: 10 copy drops in stage 3 room 2: the room cap (v3.37 MN337: 10), 22 records free");
        Check(DropPoolWhy(v, 3, 2, DROP_ABUNDANT, 11u, &fr, &inR, &ours) == DPW_SAME_KILL, "pool why: the same kill's drop lies: said so");
        memset(v, 0, sizeof v);
        for (j = 0; j < 16; ++j) v[j].state = 1, v[j].active = 1;
        Check(DropPoolWhy(v, 3, 5, DROP_ABUNDANT, 77u, &fr, &inR, &ours) == DPW_RECORDS && fr == 16, "pool why: 16 game records in use: too few free (16 of 32)");
        memset(v, 0, sizeof v);
        for (j = 0; j < 5; ++j) v[j].state = 1, v[j].active = 1;  // the most any of the user's saves holds (5, bank 2 slot 4..18)
        Check(DropPoolWhy(v, 2, 4, DROP_ABUNDANT, 77u, &fr, &inR, &ours) == DPW_FITS && DropPoolPlan(v, 2, 4, DROP_ABUNDANT, 77u, &recycle),
              "pool why: 5 records in use (the fullest of the user's saves): a drop fits");
        for (n = 0; n < 20000; ++n) {
            int lvl, st, rm, w, p;
            unsigned key;
            memset(v, 0, sizeof v);
            g_dropPureRecN = n & 1 ? 128 : 32;  // v3.37 MN337: every other pool the moved one (its room cap of 10 is reached)
            for (j = 0; j < DROP_REC_N; ++j) {
                s = s * 1664525u + 1013904223u;
                if ((s >> 28) < 7) continue;  // about 56 % in use
                v[j].state = 1, v[j].active = (s >> 8 & 7) != 0, v[j].ours = (s >> 12 & 1);
                v[j].stage = 2 + (int)(s >> 13 & 1), v[j].room = 1 + (int)(s >> 14 & 3), v[j].tier = 1 + (int)(s >> 16 & 3) % 3;
                if (n & 1) v[j].stage = 2, v[j].room = 1 + (int)(s >> 14 & 1);  // v3.37 MN337
                v[j].key = 100u + (s >> 18 & 15), v[j].seq = j;
            }
            s = s * 1664525u + 1013904223u;
            lvl = (int)(s >> 20) % DROP_LEVELS,  /* v3.38 DR338: 0..3 */ st = 2 + (int)(s >> 22 & 1), rm = 1 + (int)(s >> 23 & 3), key = 100u + (s >> 25 & 31);
            p = DropPoolPlan(v, st, rm, lvl, key, &recycle);
            w = DropPoolWhy(v, st, rm, lvl, key, &fr, &inR, &ours);
            if ((p != 0) != (w == DPW_FITS)) ++bad;
            if (w >= 0 && w < 6) seen[w] = 1;
        }
        g_dropPureRecN = 32;  // v3.37 MN337
        Check(!bad, "pool why: 20000 random pools (32 and 128 records): the reason says 'fits' exactly when the plan spawns");
        Check(seen[DPW_FITS] && seen[DPW_SAME_KILL] && seen[DPW_LEVEL] && seen[DPW_ROOM_CAP] && seen[DPW_RECORDS],
              "pool why: the random pools reach every reason (fits, same kill, off, room cap, records)");
    }
    // ---- the marker
    {
        const unsigned w = DROP_MAGIC << 16 | 1u << 12 | 5u, c = DropMarkCheck(w, 1234u, 9, 3, 7, 0x44000000u, 0x45000000u);
        Check(c != DropMarkCheck(w, 1234u, 8, 3, 7, 0x44000000u, 0x45000000u) && c != DropMarkCheck(w, 1234u, 9, 3, 8, 0x44000000u, 0x45000000u) &&
                  c != DropMarkCheck(w, 1234u, 9, 3, 7, 0x44000001u, 0x45000000u) && c != DropMarkCheck(w + 1, 1234u, 9, 3, 7, 0x44000000u, 0x45000000u),
              "marker: a reused slot (other item, room, place or word) never passes for ours");
    }
    // ---- v3.30 AS330: the session seed
    {
        const unsigned id = DropKeyKill(2, 0x02040001u, 0x0A, 0);  // the user's dog of the 17:44 / 17:49 log (char 02040001)
        unsigned seeds[64], s = 0x5D2F1B07u;
        int k, differ = 0, drops = 0, n = 0, sameSeed = 1;
        Check(DropRollKey(id, 0) == id, "seed: Fixed (0) = v3.29's roll (the identity key itself)");
        for (k = 0; k < 64; ++k) s = seeds[k] = DropSeedMix(s, (unsigned)k * 2654435761u, 77u, 0u);
        for (k = 0; k < 64; ++k) {
            sameSeed &= DropDecide(DROP_NORMAL, DRT_WEAK, DropRollKey(id, seeds[k]), 3) == DropDecide(DROP_NORMAL, DRT_WEAK, DropRollKey(id, seeds[k]), 3);
            differ += DropRollKey(id, seeds[k]) != DropRollKey(id, seeds[(k + 1) & 63]);
        }
        Check(sameSeed, "seed: within one session the same kill rolls the same (no re-roll by killing it again)");
        Check(differ == 64, "seed: every new seed gives the same kill another roll key");
        for (k = 0, n = 1; k < 64; ++k) n &= seeds[k] != 0;
        Check(n && DropSeedMix(0x5D2F1B07u, 0, 0, 0) != 0, "seed: a new seed is never 0 (0 means Fixed)");
        n = 0;
        for (k = 0; k < 200000; ++k) {  // 1 kill under 200 000 seeds: the Normal weak rate holds per kill
            s = DropSeedMix(s, (unsigned)k, 5u, 9u);
            drops += DropDecide(DROP_NORMAL, DRT_WEAK, DropRollKey(id, s), 3) != 0;
            ++n;
        }
        sprintf(b, "seed: one kill over %d sessions drops in %.2f %% (Normal weak 25 %%): a reload can re-roll it", n, 100.0 * drops / n);
        Check(fabs((double)drops / n - 0.25) < 0.006, b);
        {   // across many kills and two seeds: about 12 % each, and they differ kill by kill
            int a = 0, c = 0, both = 0, j;
            for (j = 0; j < 100000; ++j) {
                const unsigned kk = DropKeyKill(2 + j % 7, 0x02000000u + (unsigned)j, 7, 0);
                const int x = DropDecide(DROP_NORMAL, DRT_WEAK, DropRollKey(kk, seeds[3]), 3) != 0, y = DropDecide(DROP_NORMAL, DRT_WEAK, DropRollKey(kk, seeds[9]), 3) != 0;
                a += x, c += y, both += x && y;
            }
            sprintf(b, "seed: two sessions over 100 000 kills: %.2f %% / %.2f %% drop, %.2f %% in both (independent: 1.44 %%)",
                    a / 1000.0, c / 1000.0, both / 1000.0);
            Check(fabs(a / 100000.0 - 0.25) < 0.006 && fabs(c / 100000.0 - 0.25) < 0.006 && fabs(both / 100000.0 - 0.0625) < 0.003, b);
        }
        {   // the pool's duplicate rule and the record key use the identity key: a reload never makes a second drop
            DropRecView w[DROP_REC_MAX];  // v3.37 MN337
            int rc;
            memset(w, 0, sizeof w);
            w[0].state = 1, w[0].active = 1, w[0].ours = 1, w[0].stage = 2, w[0].room = 4, w[0].tier = DRT_WEAK, w[0].key = id;
            Check(!DropPoolPlan(w, 2, 4, DROP_NORMAL, id, &rc), "seed: the record keeps the identity key: its drop still lying blocks a second one");
            Check(DropRollKey(id, seeds[1]) != id, "seed: (the roll key is not the record key)");
        }
    }
    {   // the re-roll points (DropSeedStep), at 30 / 60 / 120 / 180 ticks a second
        static const int kRates[4] = { 30, 60, 120, 180 };
        int r;
        for (r = 0; r < 4; ++r) {
            DropSeedWatch w;
            const int hz = kRates[r];
            int t, tick, fires = 0, why, okPlay, okLoad, okFwd, okQuick, okReset, okCut;
            memset(&w, 0, sizeof w);
            for (t = 1000, tick = 0; tick < 600 * hz; ++tick, ++t) fires += DropSeedStep(&w, t, hz, 0, 0, 1) != 0;  // 10 min of play
            for (tick = 0; tick < 5 * hz; ++tick) fires += DropSeedStep(&w, t, hz, 0, 0, 0) != 0;  // a pause: the time stands
            for (tick = 0; tick < 90 * hz; ++tick, ++t) fires += DropSeedStep(&w, t, hz, 0, 0, 0) != 0;  // a 90 s cut-scene: it runs on
            okPlay = fires == 0;
            okCut = DropSeedStep(&w, t++, hz, 0, 0, 1) == 0;
            // a reload: the menu (no ticks), the world reset hook, the time back to the save's, a few non-gameplay ticks
            why = DropSeedStep(&w, t, hz, 0, 1, 0);
            why |= DropSeedStep(&w, 2000, hz, 0, 0, 0);
            okLoad = !why && DropSeedStep(&w, 2001, hz, 0, 0, 1) == (DSR_RESET | DSR_TIME) && DropSeedStep(&w, 2002, hz, 0, 0, 1) == 0;
            // loading a later save: the time jumps ahead (no world-reset hook: Enemy Copies not installed)
            okFwd = DropSeedStep(&w, 2003 + 11 * hz, hz, 0, 0, 1) == DSR_TIME && DropSeedStep(&w, 2004 + 11 * hz, hz, 0, 0, 1) == 0;
            // a quick load: the flag rises, the load runs (not playing), the time comes back: one re-roll at the first play tick
            t = 2005 + 11 * hz;
            why = DropSeedStep(&w, t, hz, 1, 0, 0) | DropSeedStep(&w, t + 1, hz, 1, 0, 0) | DropSeedStep(&w, 1500, hz, 0, 0, 0);
            okQuick = !why && DropSeedStep(&w, 1501, hz, 0, 0, 1) == (DSR_QUICK | DSR_TIME) && DropSeedStep(&w, 1502, hz, 0, 0, 1) == 0;
            // New Game: the reset hook, the time from 0
            okReset = DropSeedStep(&w, 0, hz, 0, 1, 1) == (DSR_RESET | DSR_TIME) && DropSeedStep(&w, 1, hz, 0, 0, 1) == 0;
            sprintf(b, "%3d Hz: play 10 min, a pause and a 90 s cut-scene: %d re-rolls; a reload, a later save, a quick load, New Game: "
                       "one each, before the first gameplay tick's kills", hz, fires);
            Check(okPlay && okCut && okLoad && okFwd && okQuick && okReset, b);
            {   // v3.30 REV330-003: a load of a save 3 ticks .. 10 s ahead re-rolls once; a 2-tick step does not
                int okSmall = 1, j;
                const int jumps[6] = { 3, 4, hz / 2, hz, 5 * hz, 10 * hz };
                for (j = 0; j < 6; ++j) {
                    DropSeedWatch v;
                    memset(&v, 0, sizeof v);
                    okSmall &= DropSeedStep(&v, 5000, hz, 0, 0, 1) == 0;
                    okSmall &= DropSeedStep(&v, 5000 + jumps[j], hz, 0, 0, 1) == DSR_TIME;
                    okSmall &= DropSeedStep(&v, 5001 + jumps[j], hz, 0, 0, 1) == 0;
                    okSmall &= DropSeedStep(&v, 5003 + jumps[j], hz, 0, 0, 1) == 0;  // a 2-tick step: kept
                }
                {   // v3.30 DROPS-001: a menu load of a save at the same game time (0, +1, +2 ticks): the load flag's edge re-rolls once
                    int d;
                    for (d = 0; d <= 2; ++d) {
                        DropSeedWatch v;
                        memset(&v, 0, sizeof v);
                        okSmall &= DropSeedStep(&v, 7000, hz, 0, 0, 1) == 0;
                        okSmall &= DropSeedStep(&v, 7000, hz, 1, 0, 0) == 0;  // the menu confirms: the flag rises (no play)
                        okSmall &= DropSeedStep(&v, 7000 + d, hz, 0, 0, 1) == DSR_QUICK;  // applied: the first gameplay tick
                        okSmall &= DropSeedStep(&v, 7001 + d, hz, 0, 0, 1) == 0;
                    }
                }
                sprintf(b, "%3d Hz: loads of a save 3 ticks, 4 ticks, 0.5 s, 1 s, 5 s and 10 s ahead re-roll once each; a 2-tick step does not; a menu load at the same time (+0..2 ticks) re-rolls once", hz);
                Check(okSmall, b);
            }
        }
    }
    TestCopies();  // v3.32 DHS332
    // v3.32 REV332-001: the copies' ledger resets on a world reset or a load, not on a bare game-time jump
    Check(DropCopyResetFor(DSR_RESET) && DropCopyResetFor(DSR_QUICK) && DropCopyResetFor(DSR_RESET | DSR_TIME) &&
          DropCopyResetFor(DSR_QUICK | DSR_TIME) && !DropCopyResetFor(DSR_TIME) && !DropCopyResetFor(0),
          "copy ledger: reset on a world reset / load (with or without a time jump), kept on a bare game-time jump");
    printf(g_fail ? "%d FAILED\n" : "all passed\n", g_fail);
    return g_fail ? 1 : 0;
}
