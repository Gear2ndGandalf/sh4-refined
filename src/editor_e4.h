// v3.111.0 EDITOR E3: the seam to unit E4 (staging\editor\COMMON_ED2.md). With E4's files in src they are used; until then a small stand-in with the
// same names, so that E3 builds and is tested alone. MERGE: once edchange_sim.h and edpanel_sim.h are in, this file is only their two includes.
#ifndef EDITOR_E4_H
#define EDITOR_E4_H
#if __has_include("edpanel_sim.h") && !defined(EDE_STANDIN)
#include "edchange_sim.h"
#include "edpanel_sim.h"
// v3.114.0 A1: "Add to it": l holds the other pack's changes (EdcTakeIn, EdnTakeIn), mine come on top. Where both changed the same thing, mine count and
// the other's go as a whole (never the height of the one with the place of the other); an enemy's numbers are each on their own. New things: the other pack's
// keep their numbers (the save game remembers by them who was killed); one of mine whose number is taken, or spent in this save (bit: of the OTHER pack's
// id), gets a free one; one that is there exactly alike is not put there twice. EDC_OK, or why not: l is not to be used then
static int EdcJoin(EdcList *l, const EdcList *mine, EdnBit bit, void *ctx)
{
    static NthList a, b;
    static unsigned char later[NTH_MAX];
    const int m = EdcWhere(mine, EDN_LO);
    int i, k;
    if (!EdnNthList(l, 0, &a) || !EdnNthList(mine, 0, &b)) return EDC_READER;
    l->n = EdcWhere(l, EDN_LO);
    for (i = 0; i < m; ++i) {
        const EdcWord *const w = &mine->w[i];
        EdcEnt e;
        for (k = l->n - 1; k >= 0 && w->kind != EDS_STAT; --k)
            if (l->w[k].thing == w->thing && l->w[k].kind == w->kind && !EdcHas(mine, l->w[k].va)) memmove(&l->w[k], &l->w[k + 1], (size_t)(--l->n - k) * sizeof l->w[0]);
        if (!EdcHas(l, w->va) && l->n >= EDC_WORDS) return EDC_FULL;
        memset(&e, 0, sizeof e), e.w = *w;
        EdcSet(l, &e, w->now);
    }
    for (i = 0; i < b.n; ++i) {
        const NthThing *const t = &b.t[i];
        for (k = 0; k < a.n && NthCompare(&a.t[k], t); ++k) {}
        later[i] = (unsigned char)(NthIsGhost(t) && NthGhostTwin(a.t, a.n, t->world, t->room, t->slot) >= 0);  // v3.120.0 GHOST: its number is a ghost's of another world there: another slot
        if (!later[i]) later[i] = k < a.n ? (memcmp(&a.t[k], t, sizeof *t) ? 1 : 2) : bit && bit(ctx, t->sort, t->world, t->room, t->slot);
    }
    for (i = 0; i < b.n; ++i) {
        if (later[i]) continue;
        if (a.n >= NTH_MAX) return EDC_OF_EDN(EDN_FULL);
        if (NthNamedTwin(a.t, a.n, &b.t[i]) >= 0) return EDC_OF_EDN(EDN_NAMED);  // v3.121.0 NAMED: both have her or him in this room
        a.t[a.n++] = b.t[i];
    }
    for (i = 0; i < b.n; ++i) {
        int slot, why;
        if (later[i] != 1) continue;
        why = EdnCanAdd(b.t[i].world, b.t[i].room, b.t[i].sort, a.t, a.n, bit, ctx, &slot);
        if (why) return EDC_OF_EDN(why);
        b.t[i].slot = (unsigned char)slot;
        if (NthIsGhost(&b.t[i]) && NthGhostTwin(a.t, a.n, b.t[i].world, b.t[i].room, slot) >= 0) return EDC_OF_EDN(EDN_TWIN);  // v3.120.0 GHOST: no slot is left for it
        if (NthNamedTwin(a.t, a.n, &b.t[i]) >= 0) return EDC_OF_EDN(EDN_NAMED);  // v3.121.0 NAMED
        a.t[a.n++] = b.t[i];
    }
    return !EdnTakeIn(l, &a) ? EDC_FULL : EdcJudge(l) ? EDC_OK : EDC_READER;
}
#else
#define EDE_IS_STANDIN
enum { EDC_OK = 0, EDC_FAR = ED_W_N, EDC_FULL, EDC_N };
static const char *EdcWhyOf(int r) { return r < ED_W_N ? kEdWhy[r] : r == EDC_FAR ? "That is too far from where the game has it" : "There are too many changes. Save them as a pack"; }
typedef struct { unsigned va, was, now; int step; } EdcOne;
typedef struct { EdcOne e[2048]; int n, at, step, key; } EdcList;  // a log; `at` = how much of it is in force
static void EdcReset(EdcList *l) { memset(l, 0, sizeof *l); }
static int EdcNow(const EdcList *l, unsigned va, unsigned *word)
{
    unsigned stock = 0, now = 0;
    int i, has = 0;
    for (i = 0; i < l->at; ++i)
        if (l->e[i].va == va) { if (!has) stock = l->e[i].was; now = l->e[i].now, has = 1; }
    if (has && word) *word = now;
    return has && now != stock;
}
static int EdcPut(EdcList *l, EdRead rd, void *ctx, const unsigned *va, const unsigned *v, int n, int key, int hold)
{
    int i, k;
    if (l->at + n > (int)(sizeof l->e / sizeof l->e[0])) return EDC_FULL;
    if (!(hold && l->key == key && l->at && l->at == l->n)) ++l->step;
    l->n = l->at, l->key = key;
    for (i = 0; i < n; ++i) {
        unsigned was = 0;
        EdU32(rd, ctx, va[i], &was);
        for (k = l->at - 1; k >= 0 && !(l->e[k].va == va[i] && l->e[k].step == l->step); --k) {}
        if (k >= 0) { l->e[k].now = v[i]; continue; }
        EdcNow(l, va[i], &was);
        l->e[l->at].va = va[i], l->e[l->at].was = was, l->e[l->at].now = v[i], l->e[l->at].step = l->step, l->n = ++l->at;
    }
    return EDC_OK;
}
static int EdcMove(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, const float place[3], int hold)
{
    const unsigned va[3] = { t->placeVa, t->placeVa + 4u, t->placeVa + 8u };
    unsigned v[3];
    (void)stage, (void)room, (void)half;
    if (t->why[ED_CH_MOVE]) return t->why[ED_CH_MOVE];
    if (fabsf(place[0] - t->place[0]) + fabsf(place[2] - t->place[2]) > 4000.0f) return EDC_FAR;
    memcpy(v, place, sizeof v);
    return EdcPut(l, rd, ctx, va, v, 3, 1 | (int)t->n << 4, hold);
}
static int EdcTurn(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, float turn, int hold)
{
    unsigned v;
    (void)stage, (void)room, (void)half;
    if (t->why[ED_CH_TURN]) return t->why[ED_CH_TURN];
    memcpy(&v, &turn, 4);
    return EdcPut(l, rd, ctx, &t->turnVa, &v, 1, 2 | (int)t->n << 4, hold);
}
static int EdcUndo(EdcList *l)
{
    const int s = l->at ? l->e[l->at - 1].step : 0;
    l->key = 0;
    while (l->at && l->e[l->at - 1].step == s) --l->at;
    return s != 0;
}
static int EdcAgain(EdcList *l)
{
    const int s = l->at < l->n ? l->e[l->at].step : 0;
    l->key = 0;
    while (l->at < l->n && l->e[l->at].step == s) ++l->at;
    return s != 0;
}
static int EdcRoomBack(EdcList *l, int stage, int room) { (void)stage, (void)room; l->at = l->n = 0; return EDC_OK; }
static int EdcCount(const EdcList *l, int stage, int room) { (void)stage, (void)room; return l->at > 0; }
enum { EDP_TEXT, EDP_STEP, EDP_DO };
typedef struct { int kind, id, on; char name[48], value[48]; const char *why; } EdpRow;
static int EdpRows(const EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int page, EdpRow *out, int cap)
{
    (void)l, (void)rd, (void)ctx, (void)stage, (void)room, (void)half;
    if (cap < 2) return 0;
    memset(out, 0, 2 * sizeof *out);
    out[0].kind = EDP_TEXT, out[0].on = 1, _snprintf_s(out[0].name, sizeof out[0].name, _TRUNCATE, "%s", page ? "All of its kind" : t->name);
    out[1].kind = EDP_STEP, out[1].id = 1, out[1].on = !t->why[ED_CH_TURN], out[1].why = kEdWhy[t->why[ED_CH_TURN]], strcpy_s(out[1].name, sizeof out[1].name, "Turn");
    return 2;
}
static int EdpStep(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int page, int id, int dir, int big)
{
    unsigned v;
    float a = t->turn;
    (void)page, (void)big;
    if (id != 1) return EDC_OK;
    if (EdcNow(l, t->turnVa, &v)) memcpy(&a, &v, 4);
    return EdcTurn(l, rd, ctx, stage, room, half, t, a + 0.0872665f * (float)dir, 0);
}
#endif
#ifndef EDE_IS_STANDIN
static const char *EdcWhyOf(int r) { return r > 0 && r < EDC_N ? kEdcWhy[r] : ""; }
#endif
#endif
