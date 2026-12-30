// v3.111.0 EDITOR E3: the seam to unit E4 (staging\editor\COMMON_ED2.md). With E4's files in src they are used; until then a small stand-in with the
// same names, so that E3 builds and is tested alone. MERGE: once edchange_sim.h and edpanel_sim.h are in, this file is only their two includes.
#ifndef EDITOR_E4_H
#define EDITOR_E4_H
#if __has_include("edpanel_sim.h") && !defined(EDE_STANDIN)
#include "edchange_sim.h"
#include "edpanel_sim.h"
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
