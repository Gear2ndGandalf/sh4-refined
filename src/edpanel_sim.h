// v3.111.0 EDITOR E4: the rows of the editor's panel for the chosen thing (test\edchange_test.c; staging\editor\COMMON_ED2.md)
// Pure rules over edchange_sim.h. Page 0 "This one", page 1 "All of its kind" (enemies only).
#ifndef EDPANEL_SIM_H
#define EDPANEL_SIM_H
#include "edchange_sim.h"

enum { EDP_TEXT, EDP_STEP, EDP_DO };
enum { EDP_ID_TITLE, EDP_ID_AWAY, EDP_ID_TURN, EDP_ID_BACK, EDP_ID_ITEM, EDP_ID_DOOR, EDP_ID_FOR, EDP_ID_HEALTH, EDP_ID_SPEED,
       EDP_ID_DAMAGE, EDP_ID_PLACE, EDP_ID_NOTE, EDP_ID_KIND, EDP_ID_VISIT };  // KIND, VISIT: new things only
typedef struct { int kind, id, on; char name[48], value[48]; const char *why; } EdpRow;  // on 0 = grey, why says why

// every word the panel says of its own
enum { EDP_W_AWAY, EDP_W_BRING, EDP_W_TURN, EDP_W_BACK, EDP_W_ITEM, EDP_W_DOOR, EDP_W_STOCK, EDP_W_SHUT, EDP_W_OPEN, EDP_W_FOR,
       EDP_W_ALL, EDP_W_EASY, EDP_W_NORMAL, EDP_W_HARD, EDP_W_HEALTH, EDP_W_SPEED, EDP_W_DAMAGE, EDP_W_KIND, EDP_W_CHECK1,
       EDP_W_CHECK2, EDP_W_VISIT, EDP_W_PLACE, EDP_W_MIXED, EDP_W_GONE, EDP_W_ORIG,
       EDP_W_NEWKIND, EDP_W_NEWVISIT, EDP_W_BOTH, EDP_W_FIRST, EDP_W_SECOND, EDP_W_HELP, EDP_W_PISTOL, EDP_W_GHOST1, EDP_W_GHOST2, EDP_W_NAMED, EDP_W_N };
static const char *const kEdpWords[EDP_W_N] = {
    "Take it away", "Bring it back", "Turn", "Back to the original", "What it holds", "This door", "As in the game",
    "Locked for good", "Always open", "For", "All levels", "Easy", "Normal", "Hard", "Health", "Speed", "Damage",
    "These count for all of its kind", "This door may stay shut:", "the story asks for more", "Only on this visit", "Place",
    "Mixed", "Taken away", "In the game",
    "Kind", "Visit", "Both", "First", "Second",
    "Only there as help after failed tries", "Only in One Weapon Mode with the pistol",  // v3.114.0 B1: Room 302
    "This ghost never dies:", "a Sword of Obedience holds it down",  // v3.120.0 GHOST
    "It waits until the story allows it" };  // v3.121.0 NAMED

typedef struct { EdpRow *out; int cap, n; } EdpOut;
static EdpRow *EdpAdd(EdpOut *o, int kind, int id, const char *name, int why)
{
    static EdpRow spare;
    EdpRow *r = o->n < o->cap ? &o->out[o->n++] : &spare;
    memset(r, 0, sizeof *r);
    r->kind = kind, r->id = id, r->on = !why, r->why = why ? kEdcWhy[why] : "";
    _snprintf(r->name, sizeof r->name - 1, "%s", name);
    return r;
}
static void EdpValue(EdpRow *r, const char *now, const char *was)  // was NULL = unchanged
{
    if (was) _snprintf(r->value, sizeof r->value - 1, "%s (was %s)", now, was);
    else _snprintf(r->value, sizeof r->value - 1, "%s", now);
}
static unsigned EdpWord(const EdcList *l, EdRead rd, void *ctx, unsigned va, unsigned *stock)
{
    unsigned s = 0, v;
    EdU32(rd, ctx, va, &s);
    if (stock) *stock = s;
    return EdcNow(l, va, &v) ? v : s;
}
static int EdpDegrees(unsigned bits)
{
    float a;
    memcpy(&a, &bits, 4);
    return EdRound(EdcWrap(a) * 180.0f / EDC_PI);
}
static const char *EdpItem(int item, char *buf)
{
    const char *s = EdItemNameOf(item);
    if (s) return s;
    _snprintf(buf, 15, kEdItemNo, item), buf[15] = 0;
    return buf;
}
static int EdpDoorState(const EdcList *l, EdRead rd, void *ctx, const EdThing *t)
{
    int i, k, changed = 0, shut = 1;
    for (i = 0; i < 2; ++i) {
        unsigned v[8], s;
        if (!t->rowVa[i]) continue;
        for (k = 1; k < 8; ++k) v[k] = EdpWord(l, rd, ctx, t->rowVa[i] + 4u * (unsigned)k, &s), changed |= v[k] != s;
        shut &= v[1] == 4u && v[2] == PLC_MSG_SHUT;
    }
    return !changed ? 0 : shut ? 1 : 2;
}
// the percent of the game's own at one level (which: as EdcNumber)
static int EdpPercent(const EdcList *l, EdRead rd, void *ctx, const EdNumbers *num, int which, int level)
{
    static const unsigned char kAt[ED_NUMS][3] = { { 0, 0, 0 }, { 12, 16, 16 }, { 20, 24, 28 } };
    int k;
    for (k = 0; k < 3; ++k) {
        unsigned s, v = EdpWord(l, rd, ctx, num->levelVa[level - 1] + kAt[which][k], &s);
        float a, b;
        memcpy(&a, &v, 4), memcpy(&b, &s, 4);
        if (b != 0.0f) return EdRound(a * 100.0f / b);
    }
    return 100;
}
// page 0 of a new thing: Kind or Item, Visit, Turn, Take it away
static void EdpNewRows(const EdcList *l, EdpOut *o, int stage, int room, const EdThing *t)
{
    NthThing h;
    EdpRow *r;
    char a[48];
    if (t->why[ED_CH_AWAY]) {  // (of the pack in use: shown, not changed)
        EdpAdd(o, EDP_TEXT, EDP_ID_NOTE, kEdcWhy[t->why[ED_CH_AWAY]], 0);
        return;
    }
    if (!EdnRead(l, stage, room, EdnSortOf(t), EdnSlotOf(t), &h)) {
        EdpAdd(o, EDP_TEXT, EDP_ID_NOTE, kEdnWhy[EDN_GONE], 0);
        return;
    }
    if (h.sort == NTH_ITEM) {
        r = EdpAdd(o, EDP_STEP, EDP_ID_ITEM, kEdpWords[EDP_W_ITEM], 0);
        EdpValue(r, EdpItem(h.item, a), NULL);
    } else {
        r = EdpAdd(o, EDP_STEP, EDP_ID_KIND, kEdpWords[EDP_W_NEWKIND], 0);
        EdpValue(r, EdnKindName(NTH_ENEMY, EdnValue(&h, EDN_WHAT)), NULL);
        if (NthIsGhost(&h)) EdpAdd(o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_GHOST1], 0), EdpAdd(o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_GHOST2], 0);  // v3.120.0 GHOST
        if (NthNamedKind(h.type, h.look)) EdpAdd(o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_NAMED], 0);  // v3.121.0 NAMED
    }
    if (h.world <= 5) {  // (worlds 6 to 8 have one list: no choice, no row)
        r = EdpAdd(o, EDP_STEP, EDP_ID_VISIT, kEdpWords[EDP_W_NEWVISIT], 0);
        EdpValue(r, kEdpWords[EDP_W_BOTH + h.visit], NULL);
    }
    if (h.sort != NTH_ENEMY || !NthWallKind(h.type)) {  // (v3.115.0 X3: a Wall Man looks away from his wall, always)
        r = EdpAdd(o, EDP_STEP, EDP_ID_TURN, kEdpWords[EDP_W_TURN], 0);
        _snprintf(a, sizeof a, "%d", h.turn);
        EdpValue(r, a, NULL);
    }
    EdpAdd(o, EDP_DO, EDP_ID_AWAY, kEdpWords[EDP_W_AWAY], 0);
}
// v3.115.0 X3: the next kind this room takes. A Wall Man needs a wall: g_edpWall finds one near a point on the floor (editor.inc; NULL: none), and
// a kind that stands comes back to the floor before it. g_edpNoWall: he was passed over because there is none
// v3.120.0 GHOST: g_edpNoGhost: ghosts were passed over, for a ghost of another world has this one's number (NthGhostTwin)
// v3.121.0 NAMED: g_edpNoNamed: Cynthia, Jasper or Richard was passed over, for the room has that one already (NthNamedTwin)
typedef int (*EdpWall)(const float *foot, float *place, float *turn);
static EdpWall g_edpWall;
static int g_edpNoWall, g_edpNoGhost, g_edpNoNamed;
static int EdpNewKind(EdcList *l, int stage, int room, int slot, const NthThing *h, int go)
{
    const int at = NthKindFind(h->type, h->look);
    float foot[3] = { (float)h->x, (float)h->y, (float)h->z }, place[3], turn = (float)h->turn * EDC_PI / 180.0f;
    static NthList all;
    int n, k, twin;
    g_edpNoWall = g_edpNoGhost = g_edpNoNamed = 0;
    if (!EdnNthList(l, 0, &all)) return EDC_READER;
    twin = NthGhostTwin(all.t, all.n, stage, room, slot) >= 0;
    if (NthWallKind(h->type)) foot[0] += 90.0f * sinf(turn), foot[1] += NTH_WALL_HIGH, foot[2] += 90.0f * cosf(turn);
    for (n = 1; n <= NTH_KINDS; ++n) {
        const NthKind *const q = &kNthKinds[k = (at + n * go + n * NTH_KINDS) % NTH_KINDS];
        if (!NthKindRoomOk(q->type, stage, room)) continue;
        if (twin && NthGhostKind(q->type)) {
            g_edpNoGhost = 1;
            continue;
        }
        if (NthNamedKind(q->type, q->look)) {  // v3.121.0 NAMED
            NthThing as = *h;
            as.type = q->type, as.look = q->look;
            if (NthNamedTwin(all.t, all.n, &as) >= 0) {
                g_edpNoNamed = 1;
                continue;
            }
        }
        if (NthWallKind(q->type)) {
            if (k != at && g_edpWall && g_edpWall(foot, place, &turn)) return EdnStand(l, stage, room, NTH_ENEMY, slot, EDN_WHAT_OF(q->type, q->look), place, turn, 0);
            if (k != at) g_edpNoWall = 1;
            continue;
        }
        return NthWallKind(h->type) ? EdnStand(l, stage, room, NTH_ENEMY, slot, EDN_WHAT_OF(q->type, q->look), foot, turn, 0)
                                    : EdnKind(l, stage, room, NTH_ENEMY, slot, EDN_WHAT_OF(q->type, q->look));
    }
    return EDC_OK;
}
// left / right / Enter on a row of page 0 of a new thing
static int EdpNewStep(EdcList *l, int stage, int room, const EdThing *t, int id, int dir, int big)
{
    const int sort = EdnSortOf(t), slot = EdnSlotOf(t), step = dir > 0 ? 1 : dir < 0 ? -1 : 0, go = step ? step : 1;
    NthThing h;
    int k;
    if (t->why[ED_CH_AWAY]) return t->why[ED_CH_AWAY];
    if (!EdnRead(l, stage, room, sort, slot, &h)) return EDC_OF_EDN(EDN_GONE);
    switch (id) {
    case EDP_ID_KIND:
        if (sort != NTH_ENEMY) return EDC_OK;
        return EdpNewKind(l, stage, room, slot, &h, go);
    case EDP_ID_ITEM:
        if (sort != NTH_ITEM) return EDC_OK;
        for (k = 0; k < NTH_ITEMS - 1 && kNthItems[k].item != h.item; ++k) {}
        return EdnKind(l, stage, room, sort, slot, kNthItems[(k + go + NTH_ITEMS) % NTH_ITEMS].item);
    case EDP_ID_VISIT: return h.world > 5 ? EDC_OK : EdnVisit(l, stage, room, sort, slot, (h.visit + go + 3) % 3);
    case EDP_ID_TURN: return step && !(sort == NTH_ENEMY && NthWallKind(h.type)) ? EdnTurn(l, stage, room, sort, slot, h.turn + step * (big ? 15 : 5), 0) : EDC_OK;
    case EDP_ID_AWAY: return EdnAway(l, stage, room, sort, slot);
    }
    return EDC_OK;
}
static int EdpRows(const EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int page, EdpRow *out, int cap)
{
    EdcList *m = (EdcList *)l;  // (its scratch only: the other visit's list and the reader's map)
    EdpOut o;
    EdpRow *r;
    unsigned s, v;
    char a[48], b[48];
    int i;
    o.out = out, o.cap = cap, o.n = 0;
    if (page && t->kind != ED_K_ENEMY) return 0;
    EdpAdd(&o, EDP_TEXT, EDP_ID_TITLE, t->name, 0);
    if (page) {
        static const int kName[ED_NUMS] = { EDP_W_HEALTH, EDP_W_SPEED, EDP_W_DAMAGE };
        EdNumbers num;
        EdNumbersOf(t->type, t->variant, &num);
        r = EdpAdd(&o, EDP_STEP, EDP_ID_FOR, kEdpWords[EDP_W_FOR], 0);
        EdpValue(r, kEdpWords[EDP_W_ALL + l->level], NULL);
        for (i = 0; i < ED_NUMS; ++i) {
            r = EdpAdd(&o, EDP_STEP, EDP_ID_HEALTH + i, kEdpWords[kName[i]], num.why[i]);
            if (num.why[i]) continue;
            {
                const int lv = l->level ? l->level : 1, p = EdpPercent(l, rd, ctx, &num, i, lv);
                const int mixed = !l->level && (EdpPercent(l, rd, ctx, &num, i, 2) != p || EdpPercent(l, rd, ctx, &num, i, 3) != p);
                if (mixed) _snprintf(a, sizeof a, "%s", kEdpWords[EDP_W_MIXED]);
                else _snprintf(a, sizeof a, "%d%%", p);
                EdpValue(r, a, mixed || p != 100 ? "100%" : NULL);
            }
        }
        EdpAdd(&o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_KIND], 0);
        return o.n;
    }
    if (t->flags & ED_F_NEW) {
        EdpNewRows(l, &o, stage, room, t);
        return o.n;
    }
    if (t->kind == ED_K_DOOR) {
        const int state = EdpDoorState(l, rd, ctx, t);
        const int why = t->why[ED_CH_LOCK] && t->why[ED_CH_OPEN] ? t->why[ED_CH_LOCK] : 0;
        r = EdpAdd(&o, EDP_STEP, EDP_ID_DOOR, kEdpWords[EDP_W_DOOR], why);
        EdpValue(r, kEdpWords[EDP_W_STOCK + state], NULL);
        if (!why && t->why[ED_CH_OPEN]) r->why = kEdcWhy[t->why[ED_CH_OPEN]];  // (lit, with the choice that is missing)
        if (!why && (t->flags & ED_F_CHECK)) {
            EdpAdd(&o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_CHECK1], 0);
            EdpAdd(&o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_CHECK2], 0);
        }
    } else {
        if (t->kind == ED_K_ENEMY) {
            int gone = 0;
            if (!t->why[ED_CH_AWAY]) gone = !EdpWord(l, rd, ctx, t->thereVa, NULL);
            r = EdpAdd(&o, EDP_DO, EDP_ID_AWAY, kEdpWords[gone ? EDP_W_BRING : EDP_W_AWAY], t->why[ED_CH_AWAY]);
            if (gone) EdpValue(r, kEdpWords[EDP_W_GONE], NULL);
        }
        if (t->kind == ED_K_PICKUP) {
            r = EdpAdd(&o, EDP_STEP, EDP_ID_ITEM, kEdpWords[EDP_W_ITEM], t->why[ED_CH_ITEM]);
            v = t->itemVa ? EdpWord(l, rd, ctx, t->itemVa, &s) : (s = t->item);
            if (t->item) EdpValue(r, EdpItem((int)v, a), NULL);
            if (t->item && v != s) EdpValue(EdpAdd(&o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_ORIG], 0), EdpItem((int)s, b), NULL);  // (two names do not fit beside each other)
            if (t->flags & (ED_F_HELP | ED_F_PISTOL)) EdpAdd(&o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[t->flags & ED_F_HELP ? EDP_W_HELP : EDP_W_PISTOL], 0);  // v3.114.0 B1
        }
        r = EdpAdd(&o, EDP_STEP, EDP_ID_TURN, kEdpWords[EDP_W_TURN], t->why[ED_CH_TURN]);
        if (t->turnVa) {
            v = EdpWord(l, rd, ctx, t->turnVa, &s);
            _snprintf(a, sizeof a, "%d", EdpDegrees(v)), _snprintf(b, sizeof b, "%d", EdpDegrees(s));
            EdpValue(r, a, v != s ? b : NULL);
        }
        if (t->placeVa) {
            unsigned was;
            for (i = 0; i < 3; ++i)
                if (EdpWord(l, rd, ctx, t->placeVa + 4u * (unsigned)i, &was) != was) break;
            if (i < 3) {
                float d = 0;
                for (i = 0; i < 3; ++i) {
                    float x;
                    v = EdpWord(l, rd, ctx, t->placeVa + 4u * (unsigned)i, NULL);
                    memcpy(&x, &v, 4);
                    d += (x - t->place[i]) * (x - t->place[i]);
                }
                r = EdpAdd(&o, EDP_TEXT, EDP_ID_PLACE, kEdpWords[EDP_W_PLACE], 0);
                _snprintf(a, sizeof a, "Moved %d", EdRound((float)sqrt(d)));
                EdpValue(r, a, NULL);
            }
        }
    }
    EdpAdd(&o, EDP_DO, EDP_ID_BACK, kEdpWords[EDP_W_BACK], 0);
    if (EdcOnlyHere(m, rd, ctx, stage, room, half, t)) EdpAdd(&o, EDP_TEXT, EDP_ID_NOTE, kEdpWords[EDP_W_VISIT], 0);
    return o.n;
}
// left / right (dir -1 / 1) or Enter (dir 0) on a row
static int EdpStep(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int page, int id, int dir, int big)
{
    const int step = dir > 0 ? 1 : dir < 0 ? -1 : 0;
    unsigned v, s;
    if ((t->flags & ED_F_NEW) && !page) return EdpNewStep(l, stage, room, t, id, dir, big);
    switch (id) {
    case EDP_ID_BACK: return dir ? EDC_OK : EdcBack(l, rd, ctx, stage, room, half, t);
    case EDP_ID_AWAY:
        if (t->why[ED_CH_AWAY]) return t->why[ED_CH_AWAY];
        return EdcAway(l, rd, ctx, stage, room, half, t, EdpWord(l, rd, ctx, t->thereVa, NULL) != 0);
    case EDP_ID_TURN: {
        float a;
        if (t->why[ED_CH_TURN]) return t->why[ED_CH_TURN];
        v = EdpWord(l, rd, ctx, t->turnVa, NULL);
        memcpy(&a, &v, 4);
        return step ? EdcTurn(l, rd, ctx, stage, room, half, t, a + (float)(step * (big ? 15 : 5)) * EDC_PI / 180.0f, 0) : EDC_OK;
    }
    case EDP_ID_ITEM: {
        int item, k;
        if (t->why[ED_CH_ITEM]) return t->why[ED_CH_ITEM];
        item = (int)EdpWord(l, rd, ctx, t->itemVa, &s);
        for (k = 0; k < 16; ++k) {
            item = (item + (step ? step : 1) + 16) % 16;
            if (PlcItemOk((unsigned)item)) break;
        }
        return EdcItem(l, rd, ctx, stage, room, half, t, item);
    }
    case EDP_ID_DOOR: {
        int state = EdpDoorState(l, rd, ctx, t), k, why = 0;
        if (t->why[ED_CH_LOCK] && t->why[ED_CH_OPEN]) return t->why[ED_CH_LOCK];
        for (k = 0; k < 3; ++k) {  // the next choice this door has
            state = (state + (step ? step : 1) + 3) % 3;
            why = state == 1 ? t->why[ED_CH_LOCK] : state == 2 ? t->why[ED_CH_OPEN] : 0;
            if (!why) break;
        }
        return EdcLock(l, rd, ctx, stage, room, half, t, state);
    }
    case EDP_ID_FOR:
        l->level = (l->level + (step ? step : 1) + 4) % 4;
        return EDC_OK;
    case EDP_ID_HEALTH: case EDP_ID_SPEED: case EDP_ID_DAMAGE: {
        const int which = id - EDP_ID_HEALTH, low = which ? 0 : 10, high = which ? 500 : 1000;
        EdNumbers num;
        int p = 100;
        EdNumbersOf(t->type, t->variant, &num);
        if (t->kind != ED_K_ENEMY) return ED_W_NUMNONE;
        if (num.why[which]) return num.why[which];
        if (step) {
            p = EdpPercent(l, rd, ctx, &num, which, l->level ? l->level : 1) + step * (big ? 50 : 10);
            p = p < low ? low : p > high ? high : p;
        }
        return EdcNumber(l, rd, ctx, t->type, t->variant, which, l->level, p);
    }
    }
    return EDC_OK;
}
#endif
