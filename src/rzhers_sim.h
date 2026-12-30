// v3.105.0 EILEEN WPN: Playable Eileen's five weapons in the item randomizer's plan, pure. Included by rando_sim.h right before RzPlanVisit.
// staging\v3105in\eileen_weapons\NOTES.md. Tests: test\rzhers_test.c.
//
// Henry's draw runs first and is v3.104.0's to the byte; hers lie OVER it, so the same seed gives the same other things:
//   1. her four stock spots that can hold anything (bag, gun, nightstick, crop) draw from Henry's list like a weapon spot;
//   2. the promise: from the seed alone each of the five gets a home world; in it, and in every later world until she has it, one slot holds it;
//   3. the chance: every other slot may turn into one of hers by her shares (H of T + H, as if she were in Henry's draw).
// Never two of one weapon in one world visit, never one she has, never a keyed spot (its condition may hide the thing), never a taken one.
// The chain: its stock spot (3:23, second half) is an object of its own that shows while the chain is not hers, and it cannot hold anything else.
// So that spot stays the game's and IS the chain's place in that world: no other slot there gets a chain, and once she has one from another
// world the game's own object is gone. She can never find it twice.
#ifndef RZHERS_SIM_H
#define RZHERS_SIM_H

enum { RZH_NONE, RZH_PROMISED, RZH_DRAWN, RZH_KEPT, RZH_FORCED, RZH_NOSLOT, RZH_SPARE };  // KEPT: her own spot, nothing else to draw; NOSLOT: due, no free slot; SPARE: due, one of the last free slots
enum { RZH_BAG, RZH_GUN, RZH_STICK, RZH_CROP, RZH_CHAIN };
// the worlds in the order the game plays them (Room 302's stages 1 and 10 are no world: nothing is promised there)
#define RZH_WORLDS 11
#define RZH_HOME_CAP 2  // homes in one world at most
static const signed char kRzhWorld[RZH_WORLDS][2] = {  // stage, second half's script
    { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 }, { 2, 1 }, { 3, 1 }, { 4, 1 }, { 5, 1 }, { 8, 0 } };
// what may be placed at this room load: the find bits, or 0 = hers are out (every spot as in v3.104.0, her stock spots stock): not Eileen or no
// export (here 0), Items Off / a world without pickup models, a One Weapon game, no script hook, or her models not resident (the loader refused)
static unsigned RzhInNow(int here, int itemsOn, int gameMode, int hookOk, int modelsOk, unsigned find)
{
    return here && itemsOn && gameMode != 1 && hookOk && modelsOk ? find & ((1u << WT_N_HERS) - 1u) : 0u;
}
// her own spots are in the pool as long as she is played, also when she has all five (the user: "her weapon spots could hold anything");
// one still to be found whose model cannot be shown keeps them the game's
static int RzhSpotsNow(int here, int itemsOn, int gameMode, int hookOk, int modelsOk, unsigned find)
{
    return here && itemsOn && gameMode != 1 && hookOk && (modelsOk || !(find & ((1u << WT_N_HERS) - 1u)));
}
static int RzhWorldOf(int stage, int visit)  // -1 = none
{
    int i;
    for (i = 0; i < RZH_WORLDS; ++i)
        if (kRzhWorld[i][0] == stage && kRzhWorld[i][1] == visit) return i;
    return -1;
}
static int RzhStageOf(int k, int stage)  // the weapon's stock spot is in this stage (Same World's set)
{
    static const signed char kS[WT_N_HERS][2] = { { 7, 7 }, { 6, 8 }, { 4, 4 }, { 2, 2 }, { 3, 3 } };
    return k >= 0 && k < WT_N_HERS && (kS[k][0] == stage || kS[k][1] == stage);
}
static unsigned RzhElsewhere(int stage)  // WtHersMask's bits "not found in this world"
{
    unsigned b = 0;
    int k;
    for (k = 0; k < WT_N_HERS; ++k)
        if (!RzhStageOf(k, stage)) b |= 1u << k;
    return b;
}
static int RzhOwnObject(int k, int stage, int visit) { return k == RZH_CHAIN && stage == 3 && visit == 1; }  // the game's own chain hangs here
// the home worlds, from the seed alone. The bag: one of the first four (something of hers early). The others: never the last world, so a missed
// one still has a world after its home; the chain no later than its own spot's world.
static void RzhHomes(unsigned seed, int *home)
{
    static const int kN[WT_N_HERS] = { 4, RZH_WORLDS - 1, RZH_WORLDS - 1, RZH_WORLDS - 1, 8 };
    int cnt[RZH_WORLDS] = { 0 }, k;
    for (k = 0; k < WT_N_HERS; ++k) {
        int w = (int)(RzHash4(seed, 0x484F4D45u, (unsigned)k, 0x48455253u) % (unsigned)kN[k]);  // 'HOME', 'HERS'
        while (cnt[w] >= RZH_HOME_CAP) w = (w + 1) % kN[k];
        ++cnt[w], home[k] = w;
    }
}
// the hidden test key [Randomizer] EileenWeaponTest: "80@7:4:1,82@4:23:1" = item @ stage : room : bit, up to five
typedef struct { unsigned char item; short stage, room, bit; } RzhForce1;
typedef struct RzHersForceS { int n; RzhForce1 f[WT_N_HERS]; } RzHersForce;
static int RzhForceParse(const char *s, RzHersForce *o)  // 1 = read whole (an empty text too: none), 0 = not that form (o: none)
{
    memset(o, 0, sizeof *o);
    while (s && *s) {
        unsigned v[4] = { 0, 0, 0, 0 };
        int j;
        for (j = 0; j < 4; ++j) {
            int d = 0;
            while (*s == ' ' || *s == '\t') ++s;
            for (; d < 4; ++d, ++s) {
                const int c = *s >= 'a' ? *s - 32 : *s;
                if (c >= '0' && c <= '9') v[j] = v[j] * (j ? 10u : 16u) + (unsigned)(c - '0');
                else if (!j && c >= 'A' && c <= 'F') v[j] = v[j] * 16u + (unsigned)(c - 'A' + 10);
                else break;
            }
            while (*s == ' ' || *s == '\t') ++s;
            if (!d || (j < 3 && *s++ != (j ? ':' : '@'))) return memset(o, 0, sizeof *o), 0;
        }
        if (o->n >= WT_N_HERS || !WtIsHers((int)v[0]) || (*s && *s != ',')) return memset(o, 0, sizeof *o), 0;
        o->f[o->n].item = (unsigned char)v[0], o->f[o->n].stage = (short)v[1], o->f[o->n].room = (short)v[2], o->f[o->n++].bit = (short)v[3];
        if (*s == ',') ++s;
    }
    return 1;
}
// she may lie at this spot: a plain / weapon spot runs the hook's script, one of her own spots a record copy with it; keyed spots never
static int RzhFits(const RzWeapons *t, int item, int kind)
{
    return t && WtIsHers(item) && t->script[item] && (kind == RZK_HERS || ((kind == RZK_PLAIN || kind == RZK_WEAPON) && t->hook[item]));
}
static void RzhPut(int k, int i, int how, unsigned char *out, RzPlanStat *st)
{
    out[i] = (unsigned char)(0x80 + k), st->hersSlot[k] = (signed char)i, st->hersHow[k] = (signed char)how;
}
// the slot of least hash among the free ones (a seed's fixed order of the world's slots for this weapon); -1 = none
static int RzhLeast(unsigned seed, int stage, int visit, int k, const RzScan *v, const int *ord, int m, const unsigned char *no)
{
    unsigned best = 0;
    int j, b = -1;
    for (j = 0; j < m; ++j) {
        const RzSlot *s = &v->s[ord[j]];
        const unsigned h = RzHash4(seed ^ 0x50524F4Du, (unsigned)(stage << 8 | visit << 4 | k), s->room, (unsigned)s->taken << 16 | s->n);  // 'PROM'
        if (!no[ord[j]] && (b < 0 || h < best)) b = ord[j], best = h;
    }
    return b;
}
static void RzPlanHers(const RzPlanIn *in, int stage, int visit, const RzScan *v, const unsigned char *pool, unsigned char *out, RzPlanStat *st)
{
    unsigned char no[RZ_VMAX], gone[RZ_VMAX];  // no: never one of hers there now; gone: taken
    int idx[RZ_VMAX], ord[RZ_VMAX], home[WT_N_HERS], prim[WT_N_HERS], due[WT_N_HERS], m = 0, i, j, k;
    const int world = RzhWorldOf(stage, visit);
    unsigned show = 0, buf[WT_N_ITEMS];  // show: the bits that may lie in this world now
    const unsigned *e = in->e, *he = in->hersE;
    int room = -1;
    for (i = 0; i < v->n && i < RZ_VMAX; ++i) {
        gone[i] = (unsigned char)(RzSlotTaken(in, &v->s[i]) != 0);
        no[i] = (unsigned char)(!pool[i] || v->s[i].kind == RZK_KEYED);
        if (!no[i]) idx[m++] = i;
    }
    RzOrder(v, idx, m, ord);
    for (k = 0; k < WT_N_HERS; ++k)
        if ((in->E >> (WT_N_HENRY + k) & 1u) && (in->hersShare >> k & 1u) && !RzhOwnObject(k, stage, visit)) show |= 1u << k;
    // 1. her own spots, from Henry's list (his weapons in the room are used; the share asked once a room)
    for (j = 0; j < m; ++j) {
        const RzSlot *s = &v->s[i = ord[j]];
        unsigned long long used = 0;
        int spotWpn, it, a;
        if (s->kind != RZK_HERS || gone[i]) continue;
        if (in->roomShares) e = in->roomShares(in->ctx, stage, s->room, buf) ? buf : NULL;
        for (a = 0; a < v->n && a < RZ_VMAX; ++a)
            if (v->s[a].room == s->room && !RzSlotTaken(in, &v->s[a]) && RzIsHenryWeapon(out[a])) used |= 1ull << WtWpnBit(out[a]);
        it = RzPickEntry(in, e, RzPlanKey(in, stage, s), RZK_HERS, used, &spotWpn);
        st->spotWpn += spotWpn;
        if (it) out[i] = (unsigned char)it;
        else if (++st->empty, k = s->item - 0x80, show >> k & 1u) RzhPut(k, i, RZH_KEPT, out, st), no[i] = 1;
    }
    // the hidden test key
    for (j = 0; in->force && j < in->force->n; ++j) {
        const RzhForce1 *f = &in->force->f[j];
        k = f->item - 0x80;
        for (i = 0; i < v->n && i < RZ_VMAX; ++i)
            if (f->stage == stage && v->s[i].room == f->room && v->s[i].taken == f->bit && !no[i] && !gone[i] && st->hersSlot[k] < 0 &&
                (in->E >> (WT_N_HENRY + k) & 1u) && RzhFits(in->wt, f->item, v->s[i].kind))
                RzhPut(k, i, RZH_FORCED, out, st), no[i] = 1;
    }
    // 2. the promise. Which slot is whose never depends on what she has already: every due one takes its first slot (taken ones count), a
    // found one leaves its slot to the draw; only one whose slot was emptied before moves to its next free slot
    RzhHomes(in->seed, home);
    {
        unsigned char res[RZ_VMAX];
        memcpy(res, no, sizeof res);
        for (i = 0; i < v->n && i < RZ_VMAX; ++i) res[i] |= v->s[i].held;  // v3.110.0 EDITOR E1: a pack holds it (it may lie out of reach): no promise there
        for (k = 0; k < WT_N_HERS; ++k) {
            due[k] = world >= 0 && !RzhOwnObject(k, stage, visit) && (in->mode == RZP_WORLD ? RzhStageOf(k, stage) : world >= home[k]);
            prim[k] = due[k] ? RzhLeast(in->seed, stage, visit, k, v, ord, m, res) : -1;
            if (prim[k] >= 0) res[prim[k]] = 1;
        }
        for (i = 0; i < v->n && i < RZ_VMAX; ++i) res[i] |= gone[i];
        // first each one's own slot, or when that was emptied the first free one of its fifth of the world (so none depends on another); then,
        // in a world almost empty, whatever is left
        for (j = 0; j < 2 * WT_N_HERS; ++j) {
            unsigned char r2[RZ_VMAX];
            int how = RZH_PROMISED, a;
            k = j % WT_N_HERS;
            if (!due[k] || !(show >> k & 1u) || st->hersSlot[k] >= 0) continue;
            i = prim[k];
            if (i >= 0 && gone[i]) i = -1;
            if (i < 0 && j < WT_N_HERS) {
                for (a = 0; a < v->n && a < RZ_VMAX; ++a)
                    r2[a] = (unsigned char)(res[a] || RzHash4(in->seed ^ 0x46494654u, (unsigned)stage, v->s[a].room, (unsigned)v->s[a].taken << 16 | v->s[a].n) % WT_N_HERS != (unsigned)k);  // 'FIFT'
                if ((i = RzhLeast(in->seed, stage, visit, k, v, ord, m, r2)) < 0) continue;
            }
            if (i < 0) how = RZH_SPARE, i = RzhLeast(in->seed, stage, visit, k, v, ord, m, res);
            if (i < 0) {  // (the last way: a slot kept for one she has)
                for (a = 0; a < v->n && a < RZ_VMAX; ++a) r2[a] = (unsigned char)(no[a] | gone[a] | v->s[a].held);  // v3.110.0 EDITOR E1: + held
                for (a = 0; a < WT_N_HERS; ++a)
                    if (a != k && prim[a] >= 0 && (show >> a & 1u) && st->hersSlot[a] < 0) r2[prim[a]] = 1;
                i = RzhLeast(in->seed, stage, visit, k, v, ord, m, r2);
            }
            if (i < 0 || !RzhFits(in->wt, 0x80 + k, v->s[i].kind)) {
                st->hersHow[k] = RZH_NOSLOT;
                continue;
            }
            RzhPut(k, i, how, out, st), no[i] = 1, res[i] = 1;
        }
    }
    // 3. the chance: H of T + H at each slot left, T = what Henry's draw had there
    for (j = 0; j < m; ++j) {
        const RzSlot *s = &v->s[i = ord[j]];
        const unsigned key = RzPlanKey(in, stage, s);
        unsigned w[WT_N_ITEMS], ww[WT_N_ITEMS], hw[WT_N_HERS];
        unsigned long long H = 0, T = 0;
        int among;
        if (s->room != room) {
            room = s->room;
            if (in->roomShares) {
                memset(buf, 0, sizeof buf);
                e = in->roomShares(in->ctx, stage, room, buf) ? buf : NULL, he = buf;
            }
        }
        if (no[i] || gone[i] || !he) continue;
        for (k = 0; k < WT_N_HERS; ++k)
            H += hw[k] = (show >> k & 1u) && st->hersSlot[k] < 0 && RzhFits(in->wt, 0x80 + k, s->kind) ? he[WT_N_HENRY + k] : 0;
        if (!H) continue;
        RzSlotWeights(in, e, s->kind, 0, w, ww);
        among = s->kind != RZK_PLAIN && RzHash4(key, 0x57535054u, 0, 0) % 100u < in->spotShare;  // RzPickEntry's own roll: weapons only
        for (k = 0; k < WT_N_HENRY; ++k) T += among ? ww[k] : w[k];
        if ((unsigned long long)RzHash4(key, 0x48455231u, 0, 0) % (T + H) >= H) continue;  // 'HER1'
        if ((k = WtPick(hw, WT_N_HERS, RzHash4(key, 0x48455232u, 0, 0))) >= 0) RzhPut(k, i, RZH_DRAWN, out, st), no[i] = 1;
    }
}
#endif
