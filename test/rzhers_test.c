// v3.105.0 EILEEN WPN: native test of Playable Eileen's five weapons in the item randomizer (src\rzhers_sim.h, src\rando_sim.h, src\weights_sim.h),
// on the stock exe's room scripts. build_rzhers_test.cmd; reads sh4.exe (read only).
// The digests of part (a) come from this same file built with /DRZH_REF against v3.104.0's headers (staging\v3104in\b1\src).
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#ifdef RZH_REF
#include "rando_sim.h"
#else
#include "../src/rando_sim.h"
#include "../src/droptable_sim.h"
#endif

static int g_fail, g_checks;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { if (++g_fail <= 40) printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)
static unsigned char *g_img;
static unsigned g_size;
static int LoadExe(const char *path)
{
    FILE *f = fopen(path, "rb");
    unsigned char *d;
    long n;
    unsigned pe, sect, i, ns;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    d = malloc(n);
    if (!d || fread(d, 1, n, f) != (size_t)n) return 0;
    fclose(f);
    pe = *(unsigned *)(d + 0x3C), ns = *(unsigned short *)(d + pe + 6), g_size = *(unsigned *)(d + pe + 0x50);
    sect = pe + 24 + *(unsigned short *)(d + pe + 20);
    g_img = calloc(g_size, 1);
    for (i = 0; i < ns; ++i) {
        const unsigned *s = (const unsigned *)(d + sect + 40 * i + 8);  // vsize, va, rsize, rptr
        const unsigned c = s[2] < s[0] || !s[0] ? s[2] : s[0];
        if (s[1] + c <= g_size) memcpy(g_img + s[1], d + s[3], c);
    }
    free(d);
    return 1;
}
static unsigned U32(unsigned va) { return *(unsigned *)(g_img + va - 0x400000u); }

static RzScan g_sc[RZ_STAGES][2];
static int g_has1[RZ_STAGES];
static RzWeapons g_wt;
static unsigned g_ans[256];
static RzWin Win(void)
{
    RzWin w;
    w.base = g_img + (RZ_DATA_LO - 0x400000u), w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    return w;
}
static void ScanAll(int hers)
{
    RzWin w = Win();
    int st, v;
    g_rzScanKeyed = 1;
#ifndef RZH_REF
    g_rzScanHers = hers;
#endif
    RzWeaponsInit(&w, &g_wt);
    for (st = 0; st < RZ_STAGES; ++st) {
        const unsigned p0 = U32(0x6553A4u + 4 * st), p1 = U32(0x6553D8u + 4 * st);
        g_has1[st] = p1 != p0;
        for (v = 0; v < 1 + g_has1[st]; ++v) {
            RzScanScript(&w, v ? p1 : p0, &g_sc[st][v]);
            RzWeaponsAdd(&g_wt, &g_sc[st][v]);
        }
    }
    RzHookAnswers(&w, g_ans);
#ifndef RZH_REF
    if (hers) CHECK(RzHersAnswers(&w, g_ans) == 5, "all five of her scripts have the stock shape");
#endif
    RzWeaponsSetHook(&g_wt, g_ans);
}

// ---------------------------------------------------------------- a plan as randomizer.inc RzPlanNow builds it
typedef struct {
    int mode, limitsOff, weaponsOut, gameMode, byRoom, scales, pipeOk, spot;
    unsigned seed, visit;
    unsigned long long owned;
    const unsigned *s;           // the player's shares
    const unsigned char *taken;  // the stage's bits
    int hersOn;
    unsigned find;
    const void *force;
} Opt;
typedef struct { unsigned char o[RZ_VMAX], p[RZ_VMAX]; unsigned r[RZ_VMAX]; RzPlanStat s; } VPlan;
typedef struct { const Opt *o; WtMask E; } Ctx;
static int SharesOf(const Opt *o, WtMask E, unsigned k, unsigned *out)  // wtstore.inc WtPlanShares
{
    unsigned e[WT_N_MAX];
    memset(out, 0, sizeof(unsigned) * WT_N_MAX);
    if (!WtEffective(o->s, WT_N_ITEMS, E, e)) return 0;
    if (o->scales) WtReroll(e, WT_N_ITEMS, WtRerollKey(o->seed, WT_ITEMS, k), 100, out);
    else memcpy(out, e, sizeof e);
    return 1;
}
static int Shares2(const Opt *o, WtMask E, unsigned k, unsigned *out)  // Henry's as v3.104.0, hers on his scale behind them
{
#ifdef RZH_REF
    return SharesOf(o, E, k, out);
#else
    unsigned all[WT_N_MAX];
    const int a = SharesOf(o, E & ~WT_HERS_MASK, k, out);
    if (E & WT_HERS_MASK) {
        const int b = SharesOf(o, E, k, all);
        WtHersScale(all, out);
        return a || b;
    }
    return a;
#endif
}
static int RoomShares(void *ctx, int stage, int room, unsigned *out)
{
    const Ctx *c = ctx;
    return Shares2(c->o, c->E, (unsigned)(stage * 1000 + room + 7) * 31u + c->o->visit, out);
}
static WtMask EOf(const Opt *o, int stage, unsigned char *why)
{
    const WtMask world = RzWorldMaskOf(&g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL);
    WtMask E;
    RzItemMaskWhyL(&E, why, 1, o->mode == RZP_WORLD && world != 0, world, o->owned, o->weaponsOut, o->pipeOk, o->limitsOff,
                   o->limitsOff ? RzHookBits(g_ans) & ((1ull << 38) - 1) : 0);
#ifndef RZH_REF
    WtHersMask(&E, why, 1, o->hersOn, o->gameMode, o->find, o->mode == RZP_WORLD ? RzhElsewhere(stage) : 0, 0);
#endif
    return E;
}
static void Plan(const Opt *o, int stage, int v, VPlan *p)
{
    static unsigned e[WT_N_MAX];
    RzPlanIn in;
    Ctx c;
    memset(&in, 0, sizeof in);
    in.mode = o->mode, in.seed = o->seed, in.roomAll = o->visit, in.owned = o->owned, in.wt = &g_wt, in.taken = o->taken;
    in.gameMode = o->gameMode, in.weaponsOut = o->weaponsOut, in.spotShare = (unsigned)o->spot, in.limitsOff = o->limitsOff, in.pipeClear = !o->pipeOk;
    in.E = EOf(o, stage, NULL);
    in.e = Shares2(o, in.E, o->visit, e) ? e : NULL;
    in.legacy = WtLegacyItems(o->s, o->mode, o->scales, o->weaponsOut) && !o->limitsOff;
    c.o = o, c.E = in.E;
    if (o->byRoom && !in.legacy) in.roomShares = RoomShares, in.ctx = &c;
#ifndef RZH_REF
    in.hersOn = o->hersOn && o->gameMode != 1, in.hersE = e, in.force = o->force;
    {
        int k;
        for (k = 0; k < WT_N_HERS; ++k) in.hersShare |= (o->s[WT_N_HENRY + k] != 0) << k;
    }
#endif
    RzPlanVisit(&in, stage, v, &g_sc[stage][v], p->o, p->p, p->r, &p->s);
}
static unsigned Fnv(unsigned h, unsigned x)
{
    int i;
    for (i = 0; i < 4; ++i, x >>= 8) h = (h ^ (x & 255u)) * 16777619u;
    return h;
}
static int IsHersSlot(const RzSlot *s) { return s->item >= 0x80; }

// (a): 2,000 seeds, every mode: the plan of v3.104.0
static unsigned g_custom[WT_N_MAX], g_few[WT_N_MAX], g_leg[WT_N_MAX];  // g_leg: v3.64's shares (the legacy draw), hers at their defaults
#define N_VAR 13
static Opt Variant(int k, unsigned seed)
{
    static const unsigned char kTaken[50 * 8] = { 0x10, 0x82, 0x01, 0x40, 0, 0, 0, 0, 0xFF, 0x03, 0, 0, 0, 0, 0, 0, 0x24, 0x49, 0x92, 0x24, 0x49 };
    Opt o;
    memset(&o, 0, sizeof o);
    o.mode = 1 + (k & 1), o.seed = seed, o.pipeOk = 1, o.spot = 50, o.s = g_leg, o.visit = seed % 3u, o.scales = 0;
    switch (k / 2) {
    case 1: o.s = g_custom, o.owned = 0x0000008000000012ull ^ ((unsigned long long)(seed & 0xFFFF) << 8); break;
    case 2: o.s = kWtBaseItems, o.limitsOff = 1, o.pipeOk = seed & 1; break;
    case 3: o.s = g_custom, o.scales = 1, o.byRoom = 1; break;
    case 4: o.s = g_few, o.taken = kTaken, o.gameMode = 2, o.spot = 100; break;
    case 5: o.gameMode = 1, o.weaponsOut = 1; break;
    case 6: o.s = kWtBaseItems, o.gameMode = 1, o.scales = 1, o.limitsOff = 1, o.taken = kTaken; break;
    }
    return o;
}
static void Digests(unsigned *out)
{
    unsigned seed;
    int k, st, v, i;
    static VPlan p;
    for (k = 0; k < N_VAR; ++k) {
        unsigned h = 2166136261u;
        for (seed = 1; seed <= 2000; ++seed) {
            const Opt o = Variant(k, seed * 2654435761u);
            for (st = 0; st < RZ_STAGES; ++st)
                for (v = 0; v < 1 + g_has1[st]; ++v) {
                    const RzScan *sc = &g_sc[st][v];
                    Plan(&o, st, v, &p);
                    for (i = 0; i < sc->n; ++i) {
                        if (IsHersSlot(&sc->s[i])) {
                            CHECK(p.o[i] == sc->s[i].item && !p.p[i] && !p.r[i], "hers out: her stock spot %d:%d stays", st, sc->s[i].room);
                            continue;
                        }
                        h = Fnv(h, sc->s[i].va), h = Fnv(h, (unsigned)p.o[i] << 8 | p.p[i]), h = Fnv(h, p.r[i]);
                    }
                    h = Fnv(h, (unsigned)(p.s.pooled << 16 | p.s.changed)), h = Fnv(h, (unsigned)(p.s.weapons << 16 | p.s.empty));
                    for (i = 0; i < 0x36; ++i) h = Fnv(h, (unsigned)p.s.cnt[i]);
                }
        }
        out[k] = h;
    }
}

#ifndef RZH_REF
#ifndef RZH_QUICK
#define RZH_QUICK 0  // 1 = no digests and 200 seeds, 2 = the digests only (the mutation runs)
#endif
#include "rzhers_ref.h"  // kRefDigest[N_VAR]: v3.104.0's
static int Chain323(int k, int st, int v) { return k == 4 && st == 3 && v == 1; }  // the game's own chain hangs there (not the plan's word for it)
static const char *Nm(int k) { return RzItemName(0x80 + k); }
// the invariants of one plan with hers in, against the same plan with hers out
static void CheckPlan(const Opt *o, int st, int v, const VPlan *p)
{
    static VPlan q;
    const RzScan *sc = &g_sc[st][v];
    Opt w = *o;
    int i, k, cnt[5] = { 0 };
    w.hersOn = 0, w.find = 0;
    Plan(&w, st, v, &q);
    for (i = 0; i < sc->n; ++i) {
        const RzSlot *s = &sc->s[i];
        const int here = WtIsHers(p->o[i]);
        if (here && !(IsHersSlot(s) && !p->p[i])) {
            k = p->o[i] - 0x80;
            if (IsHersSlot(s) && p->o[i] == s->item && p->s.hersSlot[k] != i) continue;  // (a taken spot of hers: stock)
            ++cnt[k];
            CHECK(p->s.hersSlot[k] == i && p->s.hersHow[k] != RZH_NONE && p->s.hersHow[k] != RZH_NOSLOT, "the plan says where %s lies", Nm(k));
            CHECK(o->find >> k & 1u, "%s is never planned once she has it (%d:%d)", Nm(k), st, s->room);
            CHECK(p->p[i] && s->kind != RZK_KEYED && !RzOneChoiceSlot(o->gameMode, st, s) && !RzModeRefillSlot(o->gameMode, st, s), "%s on a pool spot", Nm(k));
            CHECK(o->s[34 + k] != 0, "%s at 0 %% is never planned", Nm(k));
            CHECK(!Chain323(k, st, v), "never a second chain beside the game's own");
            CHECK(o->mode != RZP_WORLD || RzhStageOf(k, st), "Same World: %s only in its world", Nm(k));
            CHECK(IsHersSlot(s) ? p->r[i] == g_wt.script[p->o[i]] : p->r[i] == 0, "the record word of %s's spot", Nm(k));
            CHECK(!o->taken || !(o->taken[s->room * 8 + s->taken / 8] >> (s->taken % 8) & 1), "never a taken spot");
        } else if (!IsHersSlot(s)) {
            CHECK(p->o[i] == q.o[i] && p->r[i] == q.r[i] && p->p[i] == q.p[i], "every other spot as with hers out (%d:%d)", st, s->room);
        } else if (p->p[i] && p->o[i] != s->item) {
            CHECK((RzIsConsumable(p->o[i]) || RzIsHenryWeapon(p->o[i])) && p->r[i] && p->r[i] == g_wt.script[p->o[i]], "her spot holds a fitting thing (%02X)", p->o[i]);
        }
    }
    for (k = 0; k < 5; ++k) CHECK(cnt[k] <= 1, "never two of %s in one world visit (%d)", Nm(k), cnt[k]);
}
static int g_noSlot[RZH_WORLDS], g_spare, g_prom;
static Opt HersOpt(unsigned seed, int mode, int var)
{
    Opt o = Variant(0, seed);
    o.mode = mode, o.hersOn = 1, o.find = 31, o.visit = 0;
    o.s = var & 1 ? g_custom : var & 2 ? kWtBaseItems : g_leg;
    if (var & 2) o.limitsOff = 1;
    if (var & 4) o.scales = 1, o.byRoom = 1;
    return o;
}
// (b): a run through all worlds in the game's order; miss = she walks past the first `miss` sightings of each
static void Run(unsigned seed, int mode, int var, int miss, int *firstWorld, int *times, int *seenBeforeHome)
{
    static unsigned char taken[RZ_STAGES][50 * 8];
    static VPlan p;
    Opt o = HersOpt(seed, mode, var);
    int w, k, i, seen[5] = { 0 }, home[5];
    memset(taken, 0, sizeof taken);
    RzhHomes(seed, home);
    for (k = 0; k < 5; ++k) firstWorld[k] = -1, times[k] = 0;
    for (w = 0; w < RZH_WORLDS; ++w) {
        const int st = kRzhWorld[w][0], v = kRzhWorld[w][1];
        const RzScan *sc = &g_sc[st][v];
        const unsigned find0 = o.find;
        static unsigned char tk0[50 * 8];
        memcpy(tk0, taken[st], sizeof tk0);
        o.taken = taken[st], o.visit = (var & 4) ? (unsigned)w : 0;
        Plan(&o, st, v, &p);
        CheckPlan(&o, st, v, &p);
        for (k = 0; k < 5; ++k) {
            g_spare += p.s.hersHow[k] == RZH_SPARE, g_prom += p.s.hersHow[k] == RZH_PROMISED;
            const int at = p.s.hersSlot[k], own = Chain323(k, st, v) && (find0 >> k & 1u);
            if (p.s.hersHow[k] == RZH_NOSLOT) {  // only when the world has no free slot left at all; the next world takes it
                int f = 0;
                for (i = 0; i < sc->n; ++i) f += p.p[i] && sc->s[i].kind != RZK_KEYED && !WtIsHers(p.o[i]) && !(taken[st][sc->s[i].room * 8 + sc->s[i].taken / 8] >> (sc->s[i].taken % 8) & 1);
                CHECK(!f, "seed %u: %s has no slot in world %d though %d are free", seed, Nm(k), w, f);
                ++g_noSlot[w];
            } else if (mode == RZP_ALL && w >= home[k] && (find0 >> k & 1u)) CHECK(at >= 0 || own, "seed %u: %s lies in world %d (home %d, how %d)", seed, Nm(k), w, home[k], p.s.hersHow[k]);
            if (at < 0 && !own) continue;
            ++times[k];
            if (firstWorld[k] < 0) firstWorld[k] = w, *seenBeforeHome += w < home[k];
            if (seen[k]++ < miss) continue;
            o.find &= ~(1u << k);
            if (at >= 0) taken[st][sc->s[at].room * 8 + sc->s[at].taken / 8] |= (unsigned char)(1 << (sc->s[at].taken % 8));
        }
        for (k = 0; k < 5; ++k) {  // one she got another way (a drop, a gift; no slot taken): the promised others stay too
            static VPlan q;
            Opt o2 = o;
            int j;
            if (!(find0 >> k & 1u) || !p.s.pooled) continue;
            o2.find = find0 & ~(1u << k), o2.taken = tk0;
            Plan(&o2, st, v, &q);
            for (j = 0; j < 5; ++j)  // (RZH_SPARE, a world almost empty: a freed spot may be handed on)
                if (j != k && p.s.hersHow[j] == RZH_PROMISED)
                    CHECK(q.s.hersSlot[j] == p.s.hersSlot[j], "seed %u: %s stays where it was after %s came another way", seed, Nm(j), Nm(k));
        }
        if (o.find != find0) {  // finding some never moves the promised others of this world
            static VPlan q;
            Plan(&o, st, v, &q);
            CheckPlan(&o, st, v, &q);
            for (k = 0; k < 5; ++k)
                if ((o.find >> k & 1u) && p.s.hersHow[k] == RZH_PROMISED)
                    CHECK(q.s.hersSlot[k] == p.s.hersSlot[k], "seed %u: %s stays where it was after another was found", seed, Nm(k));
        }
        for (i = 0; i < sc->n; i += 3)  // she empties some spots of every world (the second half's plan sees them taken)
            if (sc->s[i].room < 50 && sc->s[i].taken < 64 && v == 0 && !WtIsHers(p.o[i])) taken[st][sc->s[i].room * 8 + sc->s[i].taken / 8] |= (unsigned char)(1 << (sc->s[i].taken % 8));
    }
}
static void TestScanHers(void)
{
    static const struct { int st, v, room, bit, item; } kS[] = { { 2, 1, 7, 10, 0x83 }, { 4, 1, 23, 1, 0x82 }, { 6, 0, 5, 2, 0x81 }, { 7, 0, 4, 1, 0x80 }, { 8, 0, 5, 2, 0x81 } };
    int st, v, i, n = 0, j;
    for (st = 0; st < RZ_STAGES; ++st)
        for (v = 0; v < 1 + g_has1[st]; ++v)
            for (i = 0; i < g_sc[st][v].n; ++i)
                if (g_sc[st][v].s[i].kind == RZK_HERS) {
                    const RzSlot *s = &g_sc[st][v].s[i];
                    int f = 0;
                    for (j = 0; j < 5; ++j) f |= kS[j].st == st && kS[j].v == v && kS[j].room == s->room && kS[j].bit == s->taken && kS[j].item == s->item;
                    printf("  her stock spot %d:%d (visit %d) bit %d item %02X record %08X\n", st, s->room, v, s->taken, s->item, s->rec);
                    CHECK(f, "a known spot of hers");
                    ++n;
                }
    CHECK(n == 5, "five stock spots (%d): bag 7:4, gun 6:5 and 8:5, nightstick 4:23, crop 2:7", n);
    {
        unsigned stock[11], c[11];
        for (i = 0; i < 11; ++i) stock[i] = U32(0x6274ACu + 4 * i);
        RzHersCopyWords(stock, 0x1234u, c);
        CHECK(stock[1] == 0x4E6D00u && c[0] == 0xC61u && !c[1] && c[2] == 0x4CD5D0u && c[3] == 0x4CD680u && c[7] == 0x1234u, "the gun's record copy: key and functions kept, no condition");
    }
    {
        RzWin w = Win();
        for (i = 0; i < RZ_HERS_ROWS; ++i) {
            const unsigned va = RzHersRowVa(&w, kRzHersRows[i].item, kRzHersRows[i].model, kRzHersRows[i].tex);
            CHECK(va && U32(va + 8) == kRzHersRows[i].item, "the model row of %02X in the stock table", kRzHersRows[i].item);
            CHECK(!RzHersRowVa(&w, kRzHersRows[i].item, 1, 2), "another table's row is left alone");
        }
        {   // the chain's own spot: the stock record has no condition; the game's own "never taken" goes in, and comes out again
            unsigned va = RzChainCondVa(&w, 0), n2 = 0, a2;
            CHECK(va == 0x6225DCu && !U32(va) && U32(RZ_CHAIN_COND) == RZ_CHAIN_CODE, "the chain's record and the game's test are the stock ones");
            CHECK(!RzChainCondVa(&w, RZ_CHAIN_COND), "our word is not there yet");
            for (a2 = 0x640000u; a2 < 0x6B0000u; a2 += 4) n2 += U32(a2) == RZ_CHAIN_REC;
            CHECK(n2 == 1 && U32(0x671F64u) == RZ_CHAIN_REC, "one room script names it (%u)", n2);
            *(unsigned *)(g_img + 0x6225DCu - 0x400000u) = RZ_CHAIN_COND;
            CHECK(!RzChainCondVa(&w, 0) && RzChainCondVa(&w, RZ_CHAIN_COND) == 0x6225DCu, "found again to put back");
            *(unsigned *)(g_img + 0x6225DCu - 0x400000u) = 0x4E6D00u;
            CHECK(!RzChainCondVa(&w, 0) && !RzChainCondVa(&w, RZ_CHAIN_COND), "a foreign condition is left alone");
            *(unsigned *)(g_img + 0x6225DCu - 0x400000u) = 0;
        }
        CHECK(RzModelFile(&w, 0x81) == 0x5A && RzModelFile(&w, 0x83) == 0x5A, "the gun and the crop come from eil_arms.bin in the stock table");
    }
}
static void TestPromise(void)
{
    unsigned n;
    int var, k, hist[5][RZH_WORLDS] = { 0 }, first[5], times[5], early = 0, cap[RZH_WORLDS], home[5];
    for (n = 1; n <= (RZH_QUICK ? 200u : 2000u); ++n) {
        const unsigned seed = n * 2246822519u + 5u;
        memset(cap, 0, sizeof cap);
        RzhHomes(seed, home);
        for (k = 0; k < 5; ++k) ++hist[k][home[k]], ++cap[home[k]];
        for (k = 0; k < RZH_WORLDS; ++k) CHECK(cap[k] <= 2, "at most two homes in one world");
        CHECK(home[0] < 4, "the bag's home is an early world");
        var = (int)(n % 8);
        Run(seed, RZP_ALL, var, 0, first, times, &early);
        for (k = 0; k < 5; ++k) CHECK(first[k] >= 0 && first[k] <= home[k] + (home[k] == 2) && times[k] == 1, "seed %u var %d: %s seen once, by its home (world %d, home %d, %d times)", seed, var, Nm(k), first[k], home[k], times[k]);
        Run(seed, RZP_ALL, var, 1, first, times, &early);  // walked past the first one
        for (k = 0; k < 5; ++k) CHECK(times[k] == 2, "seed %u var %d: %s missed once, lies again (%d)", seed, var, Nm(k), times[k]);
        Run(seed, RZP_WORLD, var, 0, first, times, &early);
        for (k = 0; k < 5; ++k) CHECK(times[k] == 1 && RzhStageOf(k, kRzhWorld[first[k]][0]), "Same World seed %u: %s in its own world (%d)", seed, Nm(k), times[k]);
    }
    printf("  promised %d times at a fixed spot, %d at one of the last free ones\n  no free slot, by world:", g_prom, g_spare);
    for (k = 0; k < RZH_WORLDS; ++k) printf(" %d", g_noSlot[k]);
    printf("\n  free pool slots by world:");
    for (k = 0; k < RZH_WORLDS; ++k) {
        const RzScan *sc = &g_sc[kRzhWorld[k][0]][kRzhWorld[k][1]];
        int i, f = 0;
        for (i = 0; i < sc->n; ++i) f += sc->s[i].kind != RZK_KEYED && sc->s[i].room < 50 && sc->s[i].taken < 64 && !RzOneChoiceSlot(1, kRzhWorld[k][0], &sc->s[i]);
        printf(" %d", f);
    }
    printf("\n");
    for (k = 0; k < 5; ++k) {
        int j;
        printf("  homes %-14s", Nm(k));
        for (j = 0; j < RZH_WORLDS; ++j) printf(" %4d", hist[k][j]);
        printf("\n");
        for (j = 0; j < (k == 0 ? 4 : k == 4 ? 8 : 10); ++j) CHECK(hist[k][j] > (RZH_QUICK ? 4 : 90), "%s's homes are spread (world %d: %d)", Nm(k), j, hist[k][j]);
    }
}
static void TestOdds(void)  // the chance follows the shares; never in One Weapon, at 0 %, without the hook, on a stock keyed spot
{
    static VPlan p;
    unsigned n, zero[WT_N_ITEMS];
    int st, v, i, k, drawn[5] = { 0 }, slots = 0, home[5];
    for (n = 1; n <= 6000; ++n)
        for (st = 2; st <= (n <= 1000 ? 8 : 2); ++st)
            for (v = 0; v < 1 + g_has1[st]; ++v) {
                Opt o = HersOpt(n * 40503u + 11u, RZP_ALL, 1);
                Plan(&o, st, v, &p);
                RzhHomes(o.seed, home);
                if (st == 2 && !v && home[0] && home[1] && home[2] && home[3] && home[4]) {  // the first world, nothing promised in it: the chance alone
                    slots += p.s.pooled;
                    for (k = 0; k < 5; ++k) drawn[k] += p.s.hersHow[k] == RZH_DRAWN;
                }
                o.gameMode = 1;
                Plan(&o, st, v, &p);
                CheckPlan(&o, st, v, &p);
                for (i = 0; i < 5; ++i) CHECK(p.s.hersSlot[i] < 0, "One Weapon game: none of hers");
                for (i = 0; i < g_sc[st][v].n; ++i) CHECK(!IsHersSlot(&g_sc[st][v].s[i]) || (!p.p[i] && p.o[i] == g_sc[st][v].s[i].item), "One Weapon game: her spots stay stock");
            }
    printf("  drawn over %d slots: bag %d gun %d stick %d crop %d chain %d\n", slots, drawn[0], drawn[1], drawn[2], drawn[3], drawn[4]);
    CHECK(drawn[0] > drawn[2] && drawn[2] > drawn[4] && drawn[3] > drawn[4] && drawn[4] > drawn[1] && drawn[1] > 0, "the draw follows the shares");
    for (n = 1; n <= 400; ++n)  // All Weapons (game mode 2): never on the Subway's row nor on Room 302's refills
        for (st = 1; st <= 2; ++st)
            for (v = 0; v < 2; ++v) {
                Opt o = HersOpt(n * 7919u, RZP_ALL, 1);
                o.gameMode = 2;
                Plan(&o, st, v, &p), CheckPlan(&o, st, v, &p);
                CHECK(st != 1 || (p.s.hersHow[0] | p.s.hersHow[1] | p.s.hersHow[2] | p.s.hersHow[3] | p.s.hersHow[4]) != RZH_PROMISED, "nothing is promised in Room 302");
            }
    memcpy(zero, kWtBaseItems, sizeof zero);
    zero[34] = 0, zero[38] = 0;
    for (n = 1; n <= 500; ++n) {
        Opt o = HersOpt(n, RZP_ALL, 0);
        o.s = zero;
        for (st = 2; st <= 8; ++st) {
            Plan(&o, st, g_has1[st], &p), CheckPlan(&o, st, g_has1[st], &p);
            CHECK(p.s.hersSlot[0] < 0 && p.s.hersSlot[4] < 0, "0 %% = not promised");
        }
        {   // her weapons' scripts not answered: nothing of hers lies anywhere but on her own spots
            static RzWeapons keep;
            keep = g_wt;
            for (k = 0; k < 5; ++k) g_wt.hook[0x80 + k] = 0;
            o.s = kWtBaseItems;
            for (st = 2; st <= 8; ++st) {
                Plan(&o, st, g_has1[st], &p);
                for (i = 0; i < g_sc[st][g_has1[st]].n; ++i) CHECK(!WtIsHers(p.o[i]) || IsHersSlot(&g_sc[st][g_has1[st]].s[i]), "without the script hook never at Henry's spots");
            }
            g_wt = keep;
        }
    }
    {
        RzHersForce f;
        Opt o = HersOpt(77, RZP_ALL, 0);
        CHECK(RzhForceParse("80@7:4:1, 82@4:23:1", &f) == 1 && f.n == 2 && f.f[1].item == 0x82 && f.f[1].stage == 4 && f.f[1].room == 23 && f.f[1].bit == 1, "the test key's text");
        CHECK(!RzhForceParse("12@7:4:1", &f) && !RzhForceParse("80@7:4", &f) && !RzhForceParse("80@7:4:1;", &f) && !f.n && RzhForceParse("", &f) == 1 && !f.n && RzhForceParse(NULL, &f) == 1, "bad texts give none");
        for (k = 0; k < 5; ++k) {
            char b[32];
            sprintf(b, "%X@7:4:1", 0x80 + k);
            RzhForceParse(b, &f), o.force = &f;
            Plan(&o, 7, 0, &p);
            CheckPlan(&o, 7, 0, &p);
            CHECK(p.s.hersHow[k] == RZH_FORCED && g_sc[7][0].s[p.s.hersSlot[k]].room == 4 && g_sc[7][0].s[p.s.hersSlot[k]].taken == 1, "%s forced onto 7:4 bit 1", Nm(k));
        }
    }
}
// (c), (d): the lists
static void TestGate(void)  // (d), (e): what turns hers off, one by one
{
    int m;
    for (m = 0; m < 32; ++m) {
        const int here = m & 1, items = m >> 1 & 1, one = m >> 2 & 1, hook = m >> 3 & 1, models = m >> 4 & 1;
        CHECK(RzhInNow(here, items, one, hook, models, 0xFFu) == (here && items && !one && hook && models ? 31u : 0u), "hers in only as Eileen, Items on, not One Weapon, script hook in, models resident (%02X)", m);
    }
    CHECK(RzhInNow(1, 1, 2, 1, 1, 5) == 5 && RzhInNow(1, 1, 0, 1, 1, 0) == 0, "the find bits as they are; none = out");
    CHECK(RzhSpotsNow(1, 1, 0, 1, 0, 0) && RzhSpotsNow(1, 1, 2, 1, 1, 4), "her spots are in the pool: she has all five, or the models are there");
    CHECK(!RzhSpotsNow(1, 1, 0, 1, 0, 4) && !RzhSpotsNow(0, 1, 0, 1, 1, 0) && !RzhSpotsNow(1, 0, 0, 1, 1, 0) && !RzhSpotsNow(1, 1, 1, 1, 1, 0) &&
          !RzhSpotsNow(1, 1, 0, 0, 1, 0), "her spots stay the game's: a model missing for one to find, Henry, Items Off, One Weapon, no script hook");
    {  // she has all five: her own spots still hold what the draw gives, the others are v3.104.0's (CheckPlan), never one of hers
        static VPlan p;
        unsigned seed;
        int st, v, i, held = 0, spots = 0;
        for (seed = 1; seed <= 200; ++seed)
            for (st = 0; st < RZ_STAGES; ++st)
                for (v = 0; v < 2; ++v) {
                    const RzScan *sc = &g_sc[st][v];
                    Opt o = HersOpt(seed, RZP_ALL, 0);
                    if (RzhWorldOf(st, v) < 0) continue;
                    o.find = 0;
                    Plan(&o, st, v, &p);
                    CheckPlan(&o, st, v, &p);
                    for (i = 0; i < sc->n; ++i)
                        if (IsHersSlot(&sc->s[i]) && p.p[i]) ++spots, held += p.o[i] != sc->s[i].item;
                }
        CHECK(spots >= 800 && held * 10 >= spots * 9, "her own spots hold something when she has all five (%d of %d)", held, spots);
        printf("she has all five: %d of %d of her own spots hold something\n", held, spots);
    }
}
static void TestMask(void)
{
    WtMask E;
    unsigned char why[WT_N_MAX];
    int k;
    RzItemMaskWhyL(&E, why, 1, 0, 0, 0, 0, 1, 1, ~0ull);
    CHECK(!(E & WT_HERS_MASK) && why[34] == WTW_EILEEN && why[38] == WTW_EILEEN, "hers out unless Playable Eileen says so");
    WtHersMask(&E, why, 1, 0, 0, 31, 0, 0);
    CHECK(!(E & WT_HERS_MASK) && why[36] == WTW_EILEEN, "Henry played: out");
    WtHersMask(&E, why, 1, 1, 1, 31, 0, 0);
    CHECK(!(E & WT_HERS_MASK) && why[36] == WTW_ONE_WEAPON, "One Weapon game: out");
    WtHersMask(&E, why, 1, 1, 0, 0x1D, 1u << 2, 1u << 3);
    CHECK((E & WT_HERS_MASK) == (WT_BIT(34) | WT_BIT(38)) && why[35] == WTW_OWNED && why[36] == WTW_WORLD && why[37] == WTW_NOT_LOADED && !why[34], "the reasons one by one");
    WtHersMask(&E, why, 0, 1, 0, 0, 0, 0);
    CHECK((E & WT_HERS_MASK) == WT_HERS_MASK, "at the title with Eileen on: all shown");
    for (k = 0; k < 5; ++k) CHECK(WtWpnBit(0x80 + k) == 40 + k && WtItemIndex(0x80 + k) == 34 + k, "bits and entries of %s", Nm(k));
    CHECK(WtWpnBit(0x10) == 0 && WtWpnBit(0x35) == 37 && WtWpnBit(0x36) == -1 && WtWpnBit(0x85) == -1 && WtWpnBit(0x0B) == -1 && WtItemMaskOwned(1ull << 41) == WT_BIT(35), "Henry's bits stay");
    CHECK(WtWhyTextOffset(WTW_EILEEN) == 254 && WtWhyTextOffset(1) == 16 && WtWhyTextOffset(WTW_N) == -1, "the reason's text id");
}
// (f) the drops: hers at their shares do not move Henry's chances; each drops as one of his weapons of its class
static void TestDrops(void)
{
    DtTable t;
    unsigned out[WT_N_MAX] = { 0 }, in[WT_N_MAX] = { 0 };
    double a[DT_CELLS], b[DT_CELLS], avg[5] = { 0 }, any = 0.0;
    int r, i, k, tilt, rows = 0;
    DtInit(&t);
    memcpy(in, kWtDefSupply, sizeof kWtDefSupply), memcpy(out, kWtDefSupply, sizeof(unsigned) * WT_N_HENRY);
    for (i = 0, k = 0; i < WT_N_HENRY; ++i) k += (int)out[i];
    CHECK(k == WT_TOTAL, "Henry's 34 shares sum to 10000 (%d)", k);
    for (k = 0; k < 5; ++k) CHECK(in[34 + k] == 20, "her default share is a weapon's (%s)", Nm(k));
    for (tilt = 0; tilt < 2; ++tilt)
        for (r = 0; r < DT_ROWS; ++r) {
            const double sa = DtNominalRaw(&t, 1.0f, r, out, tilt, a), sb = DtNominalRaw(&t, 1.0f, r, in, tilt, b);
            for (i = 0; i < WT_N_HENRY; ++i) CHECK(a[i] == b[i], "row %d tilt %d item %d: Henry's chance moved", r, tilt, i);
            for (k = 0; k < 5; ++k) {
                CHECK(a[34 + k] == 0.0, "hers out: 0");
                for (i = 0; i < WT_N_HENRY; ++i)
                    if ((kWtItems[i].flags & WTF_WEAPON) && kWtItems[i].drop == kWtItems[34 + k].drop) {
                        CHECK(fabs(b[i] - b[34 + k]) < 1e-12, "row %d tilt %d: %s drops as %s", r, tilt, Nm(k), kWtItems[i].key);
                        break;
                    }
                CHECK(i < WT_N_HENRY, "a weapon of his in the class of %s", Nm(k));
                if (tilt && kDtRowClass[r] != DTK_NONE) avg[k] += b[34 + k];
            }
            CHECK(sb >= sa && sb - sa < 0.004, "row %d tilt %d: %f more in all", r, tilt, sb - sa);
            if (tilt && kDtRowClass[r] != DTK_NONE) any += sb - sa, ++rows;
        }
    for (k = 0; k < 5; ++k) printf("  %s: %.4f %% of an average kill (1 in %.0f)\n", Nm(k), 100.0 * avg[k] / rows, rows / avg[k]);
    printf("  all five: %.3f %% (1 in %.0f)\n", 100.0 * any / rows, rows / any);
}
#endif

int main(int argc, char **argv)
{
    unsigned d[N_VAR];
    int i, k;
    if (!LoadExe(argc > 1 ? argv[1] : "sh4.exe")) return printf("no exe\n"), 1;
    for (i = 0; i < 34; ++i) g_custom[i] = 200u + (unsigned)(i * 37 % 11) * 20u, g_few[i] = 0, g_leg[i] = kWtLItems[i];
    {
        unsigned s = 0;
        for (i = 0; i < 34; ++i) s += g_custom[i];
        g_custom[0] += 10000u - s;
    }
    g_few[0] = 5000, g_few[9] = 3000, g_few[20] = 2000;
#ifdef RZH_REF
    ScanAll(0);
    Digests(d);
    printf("// v3.104.0's plans (test\\rzhers_test.c built with /DRZH_REF against staging\\v3104in\\b1\\src): 2,000 seeds, all stages, a mode variant each\nstatic const unsigned kRefDigest[N_VAR] = {");
    for (k = 0; k < N_VAR; ++k) printf("%s0x%08Xu", k ? ", " : " ", d[k]);
    printf(" };\n");
    return 0;
#else
    for (i = 34; i < 39; ++i) g_custom[i] = kWtBaseItems[i] * 2, g_few[i] = 100, g_leg[i] = kWtBaseItems[i];
    ScanAll(0);
    if (RZH_QUICK == 1) goto quick;  // (the mutation runs)
    Digests(d);
    for (k = 0; k < N_VAR; ++k) CHECK(d[k] == kRefDigest[k], "(a) variant %d: the plan of v3.104.0 (%08X, want %08X)", k, d[k], kRefDigest[k]);
    ScanAll(1);
    Digests(d);
    for (k = 0; k < N_VAR; ++k) CHECK(d[k] == kRefDigest[k], "(a) variant %d with her spots scanned: the plan of v3.104.0 (%08X, want %08X)", k, d[k], kRefDigest[k]);
    if (RZH_QUICK == 2) return printf("%d checks, %d failed\n", g_checks, g_fail), g_fail != 0;
quick:
    ScanAll(1);
    TestScanHers();
    TestGate();
    TestMask();
    TestPromise();
    TestOdds();
    TestDrops();
    printf("%d checks, %d failed\n%s\n", g_checks, g_fail, g_fail ? "FAILED" : "all passed");
    return g_fail != 0;
#endif
}
