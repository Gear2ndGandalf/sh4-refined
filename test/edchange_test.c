// v3.111.0 EDITOR E4: native test of the editor's change list and panel rows (src\edchange_sim.h, src\edpanel_sim.h) against the
// stock exe (read only; argv[1], else SH4Decomp\orig\sh4.exe). No bytes of it are in this file.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include "../src/edpanel_sim.h"
#include "../src/editor_e4.h"  // v3.120.0 GHOST: EdcJoin

static int g_fail, g_checks;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 30) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
// ---- the exe as memory: its sections at their addresses
#define BASE 0x400000u
static unsigned char *g_img;
static unsigned g_size;
static unsigned g_cut = 0xFFFFFFFFu;  // (broken tests: nothing from here on can be read)
static int Load(const char *path)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    long n;
    unsigned pe, nsec, sec, i;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc((size_t)n);
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n) return 0;
    fclose(f);
    memcpy(&pe, b + 0x3C, 4);
    nsec = b[pe + 6] | b[pe + 7] << 8;
    sec = pe + 24 + (b[pe + 20] | b[pe + 21] << 8);
    for (i = 0; i < nsec; ++i) {
        unsigned h[4];
        memcpy(h, b + sec + 40 * i + 8, 16);  // virtual size, address, raw size, raw place
        if (h[1] + h[0] > g_size) g_size = h[1] + h[0];
    }
    g_img = (unsigned char *)calloc(g_size, 1);
    for (i = 0; i < nsec; ++i) {
        unsigned h[4];
        memcpy(h, b + sec + 40 * i + 8, 16);
        memcpy(g_img + h[1], b + h[3], h[2] < h[0] ? h[2] : h[0]);
    }
    free(b);
    return 1;
}
static int Rd(void *ctx, unsigned va, void *out, unsigned n)
{
    (void)ctx;
    if (va < BASE || va - BASE >= g_size || n > g_size - (va - BASE) || va >= g_cut || n > g_cut - va) return 0;
    memcpy(out, g_img + (va - BASE), n);
    return 1;
}
static unsigned U(unsigned va) { unsigned v = 0; Rd(NULL, va, &v, 4); return v; }
static float F(unsigned bits) { float x; memcpy(&x, &bits, 4); return x; }

static EdcList L;
static PlcMap g_map;              // the test's own reader map
static unsigned char *g_file;
static unsigned g_fileLen;
static PlcU64 g_mark;
#define MEM (g_img + (PLC_LO - BASE))
static EdsChange g_out[EDC_WORDS];
static PlcWord g_w[EDC_WORDS];

static int Sentence(int why) { return why > 0 && why < EDC_N && strlen(kEdcWhy[why]) > 10; }
// the whole list through EdcOut -> EdsBuild -> the real reader; returns the number of words
static int Taken(const char *what)
{
    EdsPack p;
    PlcResult r;
    int n = EdcOut(&L, g_out, EDC_WORDS), why, f, got = 0;
    CHECK(n == L.n, "%s: out %d of %d", what, n, L.n);
    why = EdsBuildNew(&p, g_out, n, g_fileLen, g_mark, "Test", "me", "a line", 0x5E1A09C3u);
    CHECK(!why, "%s: build %d", what, why);
    if (why) return n;
    for (f = EDS_F_PLACES1; f <= EDS_F_PLACES2; ++f) {
        if (!p.f[f].len) continue;
        if (!PlcParse(p.f[f].b, p.f[f].len, g_fileLen, g_mark, MEM, &g_map, g_w, EDC_WORDS, &r))
            CHECK(0, "%s: reader refuses: %s at %08X", what, kPlcWhy[r.why], r.at);
        else {
            int i, k;
            for (i = 0; i < r.n; ++i) {
                for (k = 0; k < n && g_out[k].va != g_w[i].va; ++k) {}
                CHECK(k < n && !memcmp(g_out[k].now, &g_w[i].now, 4) && g_w[i].now != g_w[i].was, "%s: word %08X differs", what, g_w[i].va);
            }
            got += r.n;
        }
    }
    CHECK(got == n - p.nNew, "%s: the reader has %d of %d words (%d new)", what, got, n, p.nNew);
    CHECK(!p.f[EDS_F_THINGS].len == !p.nNew, "%s: the things file %u for %d", what, p.f[EDS_F_THINGS].len, p.nNew);
    if (p.nNew) {
        static NthList a, b;
        NthResult nr;
        CHECK(NthRead(p.f[EDS_F_THINGS].b, p.f[EDS_F_THINGS].len, &a, &nr), "%s: things refused: %s", what, kNthWhy[nr.why]);
        CHECK(EdnNthList(&L, 0x5E1A09C3u, &b) && a.id == b.id && a.n == b.n && !memcmp(a.t, b.t, (size_t)a.n * sizeof a.t[0]), "%s: the things differ %d %d", what, a.n, b.n);
    }
    EdsFree(&p);
    return n;
}
// the words of the list, for comparing states
typedef struct { int n; unsigned long long sum; int things; } Snap;
static Snap Take(void)
{
    Snap s;
    int i;
    s.n = L.n, s.sum = PLC_FNV0, s.things = EdcCount(&L, 0, 0);
    for (i = 0; i < L.n; ++i) s.sum = PlcFnv(s.sum, (const unsigned char *)&L.w[i], 8);  // address and word
    return s;
}
static int Same(Snap a, Snap b) { return a.n == b.n && a.sum == b.sum; }
static unsigned g_rnd = 4321;
static unsigned Rnd(unsigned n) { g_rnd = g_rnd * 1103515245u + 12345u; return (g_rnd >> 8) % n; }

static EdThing g_list[ED_ROOM_MAX];
static int List(int stage, int room, int half) { return EdListRoom(Rd, NULL, stage, room, half, g_list, ED_ROOM_MAX, NULL); }
static unsigned NowAt(unsigned va) { unsigned v; return EdcNow(&L, va, &v) ? v : U(va); }

// after one allowed change: the reader takes it, one undo leads back to nothing, again brings it, "back" clears it
static void Round(int stage, int room, int half, const EdThing *t, const char *what)
{
    Snap a = Take(), b;
    CHECK(a.n > 0, "%s %d:%d %s: nothing changed", what, stage, room, t->name);
    CHECK(EdcCount(&L, stage, room) == 1 && EdcCount(&L, 0, 0) == 1, "%s: count %d", what, EdcCount(&L, stage, room));
    Taken(what);
    CHECK(EdcUndo(&L) == 1 && L.n == 0, "%s: undo leaves %d", what, L.n);
    CHECK(EdcAgain(&L) == 1, "%s: again", what);
    b = Take();
    CHECK(Same(a, b), "%s: again differs", what);
    CHECK(EdcBack(&L, Rd, NULL, stage, room, half, t) == 0 && L.n == 0, "%s: back leaves %d", what, L.n);
    CHECK(EdcUndo(&L) == 1 && Same(a, Take()), "%s: undo of back", what);
    CHECK(EdcRoomBack(&L, stage, room) == 0 && L.n == 0, "%s: room back leaves %d", what, L.n);
    EdcReset(&L), L.mapped = 1;
}
static void Refused(int got, int want, const char *what)
{
    CHECK(got == want && Sentence(got) && L.n == 0 && L.nSteps == 0, "%s: refused gives %d, want %d", what, got, want);
    if (L.n) { EdcReset(&L); L.mapped = 1; }
}
static int HasRow(const EdpRow *r, int n, const char *name)
{
    int i;
    for (i = 0; i < n; ++i)
        if (!strcmp(r[i].name, name)) return 1;
    return 0;
}
static const EdpRow *Row(const EdpRow *r, int n, int id)
{
    int i;
    for (i = 0; i < n; ++i)
        if (r[i].id == id) return &r[i];
    return NULL;
}

static int g_done[8], g_both, g_only, g_refused;
static void Panel(int stage, int room, int half, const EdThing *t)
{
    EdpRow r[16], q[16];
    int page, n, i, k, only;
    for (page = 0; page < 2; ++page) {
        n = EdpRows(&L, Rd, NULL, stage, room, half, t, page, r, 16);
        if (page && t->kind != ED_K_ENEMY) { CHECK(!n, "page 1 of no enemy"); continue; }
        CHECK(n >= 3 && r[0].id == EDP_ID_TITLE && !strncmp(r[0].name, t->name, 47), "title of %s", t->name);
        CHECK(!page || HasRow(r, n, "These count for all of its kind"), "the sentence about its kind");
        for (i = 0; i < n; ++i) {
            CHECK(r[i].on || strlen(r[i].why) > 10, "%s: grey row %s without a reason", t->name, r[i].name);
            CHECK(strlen(r[i].value) < 47, "%s: cut off: %s", t->name, r[i].value);
            CHECK(strlen(r[i].name) > 0 && !strstr(r[i].value, "(was"), "%s: %s says was without a change", t->name, r[i].name);
        }
        for (i = 0; i < n; ++i) {
            if (r[i].kind == EDP_TEXT || r[i].id == EDP_ID_FOR) continue;
            for (k = -1; k <= 1; ++k) {
                const int why = EdpStep(&L, Rd, NULL, stage, room, half, t, page, r[i].id, k, k < 0);
                if (!r[i].on) { CHECK(Sentence(why) && !L.n, "%s: grey row %s acts (%d)", t->name, r[i].name, why); continue; }
                CHECK(why == 0, "%s: row %s dir %d refused: %s", t->name, r[i].name, k, kEdcWhy[why]);
                if (L.n) {
                    int m = EdpRows(&L, Rd, NULL, stage, room, half, t, page, q, 16);
                    const EdpRow *x = Row(q, m, r[i].id);
                    Taken(r[i].name);
                    const int words = r[i].id == EDP_ID_AWAY || r[i].id == EDP_ID_DOOR || r[i].id == EDP_ID_ITEM;  // (their words are too long for two in a row)
                    CHECK(x && x->value[0] && strlen(x->value) < 47 && (strstr(x->value, "(was") != NULL) == !words && HasRow(q, m, "In the game") == (r[i].id == EDP_ID_ITEM), "%s: %s changed without was: %s", t->name, r[i].name, x ? x->value : "-");
                    while (EdcUndo(&L)) {}
                    CHECK(!L.n, "%s: undo of a row", t->name);
                }
                EdcReset(&L), L.mapped = 1;
            }
        }
    }
    n = EdpRows(&L, Rd, NULL, stage, room, half, t, 0, r, 16);
    if (t->kind == ED_K_DOOR) {
        const int why = t->why[ED_CH_LOCK] && t->why[ED_CH_OPEN];
        CHECK(HasRow(r, n, "This door may stay shut:") == (!why && (t->flags & ED_F_CHECK) != 0), "%s: the check note", t->name);
        CHECK(Row(r, n, EDP_ID_DOOR) && Row(r, n, EDP_ID_DOOR)->on == !why, "%s: door row", t->name);
    }
    if (t->kind == ED_K_ENEMY) CHECK(Row(r, n, EDP_ID_AWAY) && Row(r, n, EDP_ID_TURN) && Row(r, n, EDP_ID_BACK), "enemy rows");
    if (t->kind == ED_K_PICKUP) CHECK(Row(r, n, EDP_ID_ITEM) && Row(r, n, EDP_ID_TURN), "pickup rows");
    only = HasRow(r, n, "Only on this visit");
    CHECK(only == EdcOnlyHere(&L, Rd, NULL, stage, room, half, t), "visit note");
    g_only += only;
    // the note says what happens: a change that reaches one visit only, though the visits differ
    if (only && !t->why[ED_CH_TURN]) {
        CHECK(!EdcTurn(&L, Rd, NULL, stage, room, half, t, t->turn + 1, 0) && L.n == 1, "note but both visits turned: %s", t->name);
        EdcReset(&L), L.mapped = 1;
    } else if (!only && !t->why[ED_CH_TURN] && U(ED_SCRIPTS_1 + 4u * stage) != U(ED_SCRIPTS_2 + 4u * stage)) {
        CHECK(!EdcTurn(&L, Rd, NULL, stage, room, half, t, t->turn + 1.2345f, 0) && L.n == 2, "no note but one visit turned: %s %d", t->name, L.n);
        EdcReset(&L), L.mapped = 1;
    }
}

// every change of every thing of every room
static void Every(void)
{
    static unsigned char seen[ED_STAGES][256];
    int stage, room, half, i, k, n;
    for (stage = 1; stage < ED_STAGES; ++stage)
        for (room = 1; room < 256; ++room)
            for (half = 0; half < 2; ++half) {
                const int two = U(ED_SCRIPTS_1 + 4u * stage) != U(ED_SCRIPTS_2 + 4u * stage);
                if (half && !two) continue;
                n = List(stage, room, half);
                for (i = 0; i < n; ++i) {
                    const EdThing t = g_list[i];
                    const EdThing *o = NULL;
                    float p[3];
                    int why;
                    if (two && t.kind != ED_K_DOOR) o = EdcTwin(&L, Rd, NULL, stage, room, half, &t);
                    memcpy(p, t.place, 12), p[0] += 250, p[2] -= 100;
                    why = EdcMove(&L, Rd, NULL, stage, room, half, &t, p, 0);
                    if (t.why[ED_CH_MOVE]) Refused(why, t.why[ED_CH_MOVE], "move");
                    else {
                        const float lim = t.flags & (ED_F_WALL | ED_F_CAREFUL) ? 300.0f : 3000.0f;
                        CHECK(!why, "move %s %d:%d refused %d", t.name, stage, room, why);
                        CHECK(NowAt(t.placeVa) == *(unsigned *)&p[0] && NowAt(t.placeVa + 8) == *(unsigned *)&p[2], "move: words");
                        if (o && !o->why[ED_CH_MOVE]) { CHECK(NowAt(o->placeVa) == *(unsigned *)&p[0], "move: the other visit"); ++g_both; }
                        CHECK(EdcMove(&L, Rd, NULL, stage, room, half, &t, t.place, 0) == 0 && L.n == 0, "move back to stock: %d left", L.n);
                        CHECK(EdcUndo(&L), "undo");
                        Round(stage, room, half, &t, "move"), ++g_done[0];
                        memcpy(p, t.place, 12), p[0] += lim - 1;
                        CHECK(EdcMove(&L, Rd, NULL, stage, room, half, &t, p, 0) == 0, "move to the edge %s", t.name);
                        Taken("edge"), EdcReset(&L), L.mapped = 1;
                        p[0] += 3;
                        Refused(EdcMove(&L, Rd, NULL, stage, room, half, &t, p, 0), EDC_FAR, "too far");
                        p[0] = F(0x7FC00000u);
                        Refused(EdcMove(&L, Rd, NULL, stage, room, half, &t, p, 0), EDC_NUMBER, "not a number");
                    }
                    why = EdcTurn(&L, Rd, NULL, stage, room, half, &t, t.turn + 1.0f + 4 * EDC_PI, 0);
                    if (t.why[ED_CH_TURN]) Refused(why, t.why[ED_CH_TURN], "turn");
                    else {
                        float x = F(NowAt(t.turnVa));
                        CHECK(!why && x >= -EDC_PI && x <= EDC_PI && fabs(EdcWrap(x - t.turn - 1.0f)) < 0.001f, "turn %s: %d %f", t.name, why, x);
                        if (o && !o->why[ED_CH_TURN]) CHECK(NowAt(o->turnVa) == NowAt(t.turnVa), "turn: the other visit");
                        CHECK(EdcTurn(&L, Rd, NULL, stage, room, half, &t, t.turn, 0) == 0 && L.n == 0, "turn back to stock: %d left", L.n);
                        CHECK(EdcUndo(&L), "undo");
                        Round(stage, room, half, &t, "turn"), ++g_done[1];
                    }
                    why = EdcAway(&L, Rd, NULL, stage, room, half, &t, 1);
                    if (t.why[ED_CH_AWAY]) Refused(why, t.why[ED_CH_AWAY], "away");
                    else {
                        CHECK(!why && NowAt(t.thereVa) == 0, "away %s %d", t.name, why);
                        if (o && !o->why[ED_CH_AWAY]) CHECK(NowAt(o->thereVa) == 0, "away: the other visit");
                        CHECK(EdcAway(&L, Rd, NULL, stage, room, half, &t, 0) == 0 && L.n == 0, "there again");
                        CHECK(EdcUndo(&L), "undo");
                        Round(stage, room, half, &t, "away"), ++g_done[2];
                    }
                    if (t.why[ED_CH_ITEM]) Refused(EdcItem(&L, Rd, NULL, stage, room, half, &t, 1), t.why[ED_CH_ITEM], "item");
                    else {
                        for (k = 0; k < 13; ++k) {
                            why = EdcItem(&L, Rd, NULL, stage, room, half, &t, k);
                            if (!PlcItemOk(k)) Refused(why, EDC_ITEM, "item number");
                            else if (k == t.item) CHECK(!why && !L.n, "own item: %d", L.n);
                            else {
                                CHECK(!why && NowAt(t.itemVa) == (unsigned)k, "item %d refused %d at %d:%d", k, why, stage, room);
                                Round(stage, room, half, &t, "item"), ++g_done[3];
                            }
                        }
                    }
                    if (t.kind == ED_K_DOOR) {
                        for (k = 1; k <= 2; ++k) {
                            const int want = t.why[k == 1 ? ED_CH_LOCK : ED_CH_OPEN];
                            why = EdcLock(&L, Rd, NULL, stage, room, half, &t, k);
                            if (want) Refused(why, want, "lock");
                            else {
                                int m;
                                CHECK(!why, "lock %d of door %d:%d refused %d", k, stage, t.n, why);
                                for (m = 0; m < 2; ++m) {
                                    unsigned va = t.rowVa[m];
                                    if (!va) continue;
                                    CHECK(NowAt(va + 4) == (k == 1 ? 4u : 5u) && NowAt(va + 8) == (k == 1 ? 0x618B40u : 0u) && !NowAt(va + 12) &&
                                          !NowAt(va + 16) && !NowAt(va + 20) && !NowAt(va + 24) && !NowAt(va + 28), "lock words %d:%d", stage, t.n);
                                }
                                if (k == 1)
                                    for (m = 0; m < t.nMates; ++m) {
                                        unsigned va[2] = { 0, 0 };
                                        unsigned char ty[2];
                                        EdLocks(Rd, NULL, stage, t.mate[m], va, ty);
                                        CHECK(va[0] && NowAt(va[0] + 4) == 4u, "mate %d of door %d:%d", t.mate[m], stage, t.n);
                                    }
                                CHECK(EdcLock(&L, Rd, NULL, stage, room, half, &t, 0) == 0 && !L.n, "lock state 0 leaves %d", L.n);
                                CHECK(EdcUndo(&L), "undo");
                                Round(stage, room, half, &t, "lock"), ++g_done[3 + k];
                            }
                        }
                    } else Refused(EdcLock(&L, Rd, NULL, stage, room, half, &t, 1), ED_W_ONLYDOOR, "lock of no door");
                    if (seen[stage][room] < 2) Panel(stage, room, half, &t);
                }
                if (n > 0) ++seen[stage][room];
            }
}

static void Numbers(void)
{
    static const int kP[] = { -1, 0, 9, 10, 50, 100, 110, 500, 501, 1000, 1001 };
    int type, variant, which, level, i, why;
    EdNumbers num;
    for (type = 1; type < ED_TYPES; ++type)
        for (variant = 0; variant < kEdVariants[type]; ++variant)
            for (which = 0; which < 3; ++which)
                for (level = 0; level < 4; ++level)
                    for (i = 0; i < 11; ++i) {
                        const int p = kP[i], lo = which ? 0 : 10, hi = which ? 500 : 1000;
                        EdNumbersOf(type, variant, &num);
                        why = EdcNumber(&L, Rd, NULL, type, variant, which, level, p);
                        if (num.why[which]) Refused(why, num.why[which], "number");
                        else if (p < lo || p > hi) Refused(why, EDC_PERCENT, "percent");
                        else if (p == 100) CHECK(!why && !L.n, "100%% changes %d", L.n);
                        else {
                            const unsigned va = num.levelVa[level ? level - 1 : 2] + (which == 0 ? 0 : which == 1 ? 12 : 20);
                            float want = F(U(va)) * p / 100.0f;
                            if (!which && want < 1) want = 1;
                            CHECK(!why, "number %d/%d %d %d %d%%: %d", type, variant, which, level, p, why);
                            CHECK(fabs(F(NowAt(va)) - want) < 0.001f, "number word %f want %f", F(NowAt(va)), want);
                            if (level) CHECK(NowAt(num.levelVa[level % 3]) == U(num.levelVa[level % 3]), "another level changed");
                            if (L.n) { Taken("number"); CHECK(EdcCount(&L, 0, 0) == 1 && EdcCount(&L, 2, 4) == 0, "number count"); }
                            CHECK(EdcUndo(&L) == (F(U(va)) != want || L.nSteps > 0) || !L.n, "undo number");
                            CHECK(!L.n, "number undo leaves %d", L.n);
                            EdcReset(&L), L.mapped = 1;
                        }
                    }
    // the panel's steps: 10 a step, 50 big, inside the ends
    {
        EdThing t;
        EdpRow r[16];
        int n;
        memset(&t, 0, sizeof t);
        t.kind = ED_K_ENEMY, t.type = 3;
        EdNumbersOf(3, 0, &num);
        CHECK(EdpStep(&L, Rd, NULL, 2, 4, 0, &t, 1, EDP_ID_HEALTH, 1, 0) == 0, "step up");
        CHECK(fabs(F(NowAt(num.levelVa[0])) - F(U(num.levelVa[0])) * 1.1f) < 0.01f, "step 10");
        CHECK(EdpStep(&L, Rd, NULL, 2, 4, 0, &t, 1, EDP_ID_HEALTH, 1, 1) == 0 && fabs(F(NowAt(num.levelVa[0])) - F(U(num.levelVa[0])) * 1.6f) < 0.01f, "big step 50");
        for (n = 0; n < 40; ++n) CHECK(EdpStep(&L, Rd, NULL, 2, 4, 0, &t, 1, EDP_ID_SPEED, -1, 1) == 0, "speed down");
        CHECK(F(NowAt(num.levelVa[0] + 12)) == 0.0f, "speed ends at 0");
        L.level = 0;
        EdpStep(&L, Rd, NULL, 2, 4, 0, &t, 1, EDP_ID_FOR, 1, 0);
        CHECK(L.level == 1 && EdpStep(&L, Rd, NULL, 2, 4, 0, &t, 1, EDP_ID_DAMAGE, 1, 0) == 0, "for Easy");
        n = EdpRows(&L, Rd, NULL, 2, 4, 0, &t, 1, r, 16);
        CHECK(!strcmp(Row(r, n, EDP_ID_FOR)->value, "Easy") && !strcmp(Row(r, n, EDP_ID_DAMAGE)->value, "110% (was 100%)"), "rows of Easy: %s", Row(r, n, EDP_ID_DAMAGE)->value);
        L.level = 0;
        n = EdpRows(&L, Rd, NULL, 2, 4, 0, &t, 1, r, 16);
        CHECK(!strncmp(Row(r, n, EDP_ID_DAMAGE)->value, "Mixed", 5), "mixed: %s", Row(r, n, EDP_ID_DAMAGE)->value);
        CHECK(EdpStep(&L, Rd, NULL, 2, 4, 0, &t, 1, EDP_ID_HEALTH, 0, 0) == 0 && NowAt(num.levelVa[1]) == U(num.levelVa[1]), "Enter = the game's own");
        Taken("steps");
        EdcReset(&L), L.mapped = 1;
    }
}

// a pool of things from many rooms for the random runs
typedef struct { int stage, room, half; EdThing t; } Item;
static Item *g_pool;
static int g_nPool;
static void Pool(void)
{
    int stage, room, half, i, n;
    g_pool = (Item *)calloc(8000, sizeof *g_pool);
    for (stage = 1; stage < ED_STAGES; ++stage)  // (v3.114.0 B1: from Room 302 on)
        for (room = 1; room < 256; ++room)
            for (half = 0; half < 2; ++half) {
                if (half && U(ED_SCRIPTS_1 + 4u * stage) == U(ED_SCRIPTS_2 + 4u * stage)) continue;
                n = List(stage, room, half);
                for (i = 0; i < n && g_nPool < 8000; ++i) {
                    const EdThing *t = &g_list[i];
                    int k, any = 0;
                    for (k = 0; k < ED_CH_N; ++k) any |= !t->why[k];
                    if (!any) continue;
                    g_pool[g_nPool].stage = stage, g_pool[g_nPool].room = room, g_pool[g_nPool].half = half, g_pool[g_nPool++].t = *t;
                }
            }
}
static int Change(const Item *x, int op, int hold)
{
    const EdThing *t = &x->t;
    float p[3];
    memcpy(p, t->place, 12), p[0] += (float)Rnd(400) - 200, p[1] += (float)Rnd(40) - 20;
    switch (op) {
    case 0: return EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, t, Rnd(8) ? p : t->place, hold);
    case 1: return EdcTurn(&L, Rd, NULL, x->stage, x->room, x->half, t, Rnd(8) ? (float)Rnd(1200) / 100 - 6 : t->turn, hold);
    case 2: return EdcAway(&L, Rd, NULL, x->stage, x->room, x->half, t, Rnd(2));
    case 3: return EdcItem(&L, Rd, NULL, x->stage, x->room, x->half, t, 1 + Rnd(11));
    case 4: return EdcLock(&L, Rd, NULL, x->stage, x->room, x->half, t, Rnd(3));
    case 5: return EdcNumber(&L, Rd, NULL, 1 + Rnd(18), Rnd(2), Rnd(3), Rnd(4), 10 * (1 + Rnd(30)));
    case 6: return EdcBack(&L, Rd, NULL, x->stage, x->room, x->half, t);
    default: return EdcRoomBack(&L, x->stage, x->room);
    }
}
// v3.114.0 B1: each of Room 302's nine pickups: moved, turned, another item; both halves change; the real reader takes the pack; the panel says when it is there
static void Flat302(void)
{
    int i, k, n, seen = 0;
    for (i = 0; i < g_nPool; ++i) {
        const Item *x = &g_pool[i];
        EdpRow r[24];
        float p[3];
        int help = 0, pistol = 0;
        if (x->stage != 1) continue;
        EdcReset(&L), memcpy(p, x->t.place, 12), p[0] += 30, p[1] += 5, p[2] -= 20;
        CHECK(!EdcMove(&L, Rd, NULL, 1, x->room, x->half, &x->t, p, 0) && !EdcTurn(&L, Rd, NULL, 1, x->room, x->half, &x->t, 0.5f, 0) && !EdcItem(&L, Rd, NULL, 1, x->room, x->half, &x->t, x->t.item == 10 ? 9 : 10), "302: #%d", x->t.n);
        n = Taken("302");
        CHECK(n == 10, "302: #%d: %d words, not 5 for each visit", x->t.n, n);
        n = EdpRows(&L, Rd, NULL, 1, x->room, x->half, &x->t, 0, r, 24);
        for (k = 0; k < n; ++k) help += !strcmp(r[k].name, "Only there as help after failed tries"), pistol += !strcmp(r[k].name, "Only in One Weapon Mode with the pistol");
        CHECK(help == (x->room == 1) && pistol == (x->room == 4), "302: #%d: the panel says when", x->t.n);
        ++seen;
    }
    CHECK(seen == 18, "302: %d of 18", seen);
    EdcReset(&L);
}
// random changes with undo and again against a plain model: a list of the states
static void Random(void)
{
    static Snap state[20000];
    int at = 0, top = 0, floor = 0, it, hot[60], i;
    for (i = 0; i < 60; ++i) hot[i] = Rnd(g_nPool);
    EdcReset(&L);
    state[0] = Take();
    for (it = 0; it < 10000; ++it) {
        const int what = Rnd(12), x = Rnd(2) ? hot[Rnd(60)] : (int)Rnd(g_nPool);
        if (what == 8) {
            const int got = EdcUndo(&L);
            CHECK(got == (at > floor), "it %d: undo %d at %d floor %d", it, got, at, floor);
            if (got) --at;
        } else if (what == 9) {
            const int got = EdcAgain(&L);
            CHECK(got == (at < top), "it %d: again %d", it, got);
            if (got) ++at;
        } else {
            const int why = Change(&g_pool[x], what > 7 ? (int)Rnd(2) : what, 0);
            const Snap s = Take();
            CHECK(why >= 0 && why < EDC_N && why != EDC_READER && why != EDC_BROKEN, "it %d: op %d gives %d", it, what, why);
            if (why) CHECK(Same(s, state[at]), "it %d: refused but changed", it);
            if (!Same(s, state[at])) {
                state[++at] = s, top = at;
                if (at - floor > EDC_STEPS) floor = at - EDC_STEPS;
            }
        }
        CHECK(Same(Take(), state[at]), "it %d: op %d: not the model's state", it, what);
        CHECK(EdcCount(&L, 0, 0) <= L.n, "count");
        if (it % 250 == 0) Taken("random");
    }
    Taken("random end");
    while (EdcAgain(&L)) ++at;
    CHECK(at == top, "again to the top");
    while (EdcUndo(&L)) --at;
    CHECK(at == floor && Same(Take(), state[floor]), "undo to the oldest step");
    // a short run: all the way back to the start
    EdcReset(&L);
    for (it = 0; it < 200; ++it) Change(&g_pool[hot[Rnd(60)]], Rnd(8), 0);
    CHECK(L.n > 0, "short run is empty");
    Taken("short");
    while (EdcUndo(&L)) {}
    CHECK(!L.n && !EdcCount(&L, 0, 0), "back to the start: %d", L.n);
}

static const Item *Movable(int from, int flags)
{
    int i;
    for (i = from; i < g_nPool; ++i)
        if (!g_pool[i].t.why[ED_CH_MOVE] && !g_pool[i].t.why[ED_CH_TURN] && !(g_pool[i].t.flags & flags)) return &g_pool[i];
    return NULL;
}
static void Drag(void)
{
    const Item *x = Movable(0, ED_F_WALL | ED_F_CAREFUL), *y = Movable((int)(x - g_pool) + 40, ED_F_WALL | ED_F_CAREFUL);
    float p[3], q[3];
    int i, n;
    Snap first;
    CHECK(x->room != y->room || x->stage != y->stage, "two rooms");
    EdcReset(&L);
    memcpy(p, x->t.place, 12);
    p[0] += 10;
    CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, p, 0), "drag start");
    first = Take();
    for (i = 0; i < 20; ++i) { p[0] += 5, p[2] += 3; CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, p, 1), "drag"); }
    CHECK(L.nSteps == 1, "a drag is one step: %d", L.nSteps);
    CHECK(EdcUndo(&L) && !L.n && EdcAgain(&L) && !Same(first, Take()) && NowAt(x->t.placeVa) == *(unsigned *)&p[0], "undo and again of a drag");
    // hold 0 begins a new step, even of the same thing
    p[0] += 5; CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, p, 0) && L.nSteps == 2, "new step");
    // another thing with hold 1 does not join
    memcpy(q, y->t.place, 12), q[0] += 10;
    CHECK(!EdcMove(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, q, 1) && L.nSteps == 3, "another thing: %d", L.nSteps);
    // a turn of it is its own step
    CHECK(!EdcTurn(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, y->t.turn + 1, 1) && L.nSteps == 4, "a turn: %d", L.nSteps);
    // a new drag begun on the spot does not join the old one
    CHECK(!EdcTurn(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, y->t.turn + 1, 0) && L.nSteps == 4, "no change, no step");
    CHECK(!EdcTurn(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, y->t.turn + 2, 1) && L.nSteps == 5, "after it: %d", L.nSteps);
    // dragged back to where it began: the step goes
    CHECK(!EdcTurn(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, y->t.turn + 1, 1) && L.nSteps == 4, "back to the begin: %d", L.nSteps);
    // a new change after an undo cuts the "again" steps off
    CHECK(EdcUndo(&L) && EdcUndo(&L) && EdcTurn(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, x->t.turn + 2, 0) == 0, "cut");
    CHECK(!EdcAgain(&L), "nothing again");
    // a drag step does not survive an undo and again
    n = L.nSteps;
    CHECK(EdcUndo(&L) && EdcAgain(&L) && !EdcTurn(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, x->t.turn + 2.5f, 1) && L.nSteps == n + 1, "no join after undo");
    CHECK(EdcOut(&L, g_out, L.n - 1) == -1, "out too small");
    // the steps' room is full while a drag takes in a new word: the oldest step goes, the word is kept for undo
    {
        Snap one;
        int k, len;
        EdcReset(&L);
        CHECK(!EdcTurn(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, y->t.turn + 1, 0), "old step");
        one = Take();
        memcpy(p, x->t.place, 12), p[0] += 20;
        CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, p, 0), "drag");
        len = L.s[1].n;
        memmove(L.e + EDC_POOL - len, L.e + L.s[1].first, len * sizeof L.e[0]);
        for (k = L.s[0].n; k < EDC_POOL - len; ++k) L.e[k] = L.e[0];
        L.s[0].n = L.s[1].first = EDC_POOL - len, L.nEnt = EDC_POOL;
        p[2] += 30;
        CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, p, 1) && L.nSteps == 1, "drag into a full pool: %d", L.nSteps);
        CHECK(EdcUndo(&L) && Same(one, Take()), "undo after a full pool");
    }
}

static void Full(void)
{
    int i, pass, why = 0, full = 0, n = 0;
    Snap before;
    EdcReset(&L);
    for (pass = 0; pass < 4; ++pass) {
        for (i = 0; i < g_nPool; ++i) {
            const Item *x = &g_pool[i];
            const EdThing *t = &x->t;
            float p[3];
            before = Take();
            memcpy(p, t->place, 12), p[0] += 100 + pass, p[1] += 7, p[2] += 9;
            if (pass == 0 && !t->why[ED_CH_MOVE]) why = EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, t, p, 0);
            else if (pass == 1 && !t->why[ED_CH_TURN]) why = EdcTurn(&L, Rd, NULL, x->stage, x->room, x->half, t, t->turn + 1, 0);
            else if (pass == 2 && !t->why[ED_CH_LOCK]) why = EdcLock(&L, Rd, NULL, x->stage, x->room, x->half, t, 1);
            else if (pass == 3 && !t->why[ED_CH_AWAY]) why = EdcAway(&L, Rd, NULL, x->stage, x->room, x->half, t, 1);
            else continue;
            if (why == EDC_FULL) { ++full; CHECK(Same(before, Take()), "full but changed"); }
            else CHECK(!why, "fill %d", why);
        }
        if (pass == 1)
            for (i = 1; i < ED_TYPES; ++i)
                for (n = 0; n < 3; ++n) EdcNumber(&L, Rd, NULL, i, 0, n, 0, 130);
    }
    printf("full: %d words, %d things, %d times full, %d steps\n", L.n, EdcCount(&L, 0, 0), full, L.nSteps);
    CHECK(full > 0 && L.n <= EDC_WORDS && L.n > EDC_WORDS - 16, "the list fills: %d %d", L.n, full);
    CHECK(L.nSteps == EDC_STEPS, "steps %d", L.nSteps);
    Taken("full");
    for (n = 0; EdcUndo(&L); ++n) {}
    CHECK(n == EDC_STEPS && L.n > 0, "256 steps back, older changes stay: %d %d", n, L.n);
    Taken("full undone");
    for (n = 0; EdcAgain(&L); ++n) {}
    CHECK(n == EDC_STEPS && L.n > EDC_WORDS - 16, "again");
    // the whole list back: every room, then the numbers are left
    for (i = 0; i < g_nPool; ++i) CHECK(EdcRoomBack(&L, g_pool[i].stage, g_pool[i].room) == 0, "room back");
    for (i = 0; i < L.n; ++i) CHECK(L.w[i].kind == EDS_STAT, "left after all rooms: kind %d", L.w[i].kind);
    Taken("numbers only");
}

static void Rules(void)
{
    const Item *x = NULL, *y = NULL;
    EdThing o;
    float p[3];
    int i, k;
    // two words change places in a full list: the one that leaves goes first, nothing runs over
    {
        EdcEnt e[2];
        EdcStep keep;
        EdcReset(&L);
        for (i = 0; i < EDC_WORDS; ++i) memset(&L.w[i], 0, sizeof L.w[i]), L.w[i].va = 1000u + 8u * i, L.w[i].now = 1;
        L.n = EDC_WORDS, L.s[0].first = 12345, L.s[0].n = 678, keep = L.s[0];
        memset(e, 0, sizeof e);
        e[0].w.va = 1004, e[0].before = 0, e[0].after = 5;
        e[1].w.va = 1000u + 8u * (EDC_WORDS - 1), e[1].before = 1, e[1].after = 0;
        EdcPlay(&L, e, 2, 1);
        CHECK(L.n == EDC_WORDS && L.w[1].va == 1004 && !memcmp(&keep, &L.s[0], sizeof keep), "swap in a full list");
        EdcReset(&L);
    }
    // one thing seen from both visits is one thing
    for (i = 0; i < g_nPool && !x; ++i) {
        const Item *c = &g_pool[i];
        const EdThing *f;
        if (c->half || c->t.why[ED_CH_MOVE] || c->t.why[ED_CH_TURN] || (c->t.flags & (ED_F_WALL | ED_F_CAREFUL))) continue;
        f = EdcTwin(&L, Rd, NULL, c->stage, c->room, 0, &c->t);
        if (f && f->turnVa != c->t.turnVa && !f->why[ED_CH_TURN] && !f->why[ED_CH_MOVE]) x = c, o = *f;
    }
    CHECK(x != NULL, "no twin");
    if (!x) return;
    EdcReset(&L);
    memcpy(p, x->t.place, 12), p[0] += 20;
    CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, 0, &x->t, p, 0), "move");
    CHECK(!EdcTurn(&L, Rd, NULL, x->stage, x->room, 1, &o, o.turn + 1, 0), "turn from the other visit");
    CHECK(EdcCount(&L, x->stage, x->room) == 1 && EdcCount(&L, 0, 0) == 1, "one thing: %d", EdcCount(&L, 0, 0));
    CHECK(!EdcBack(&L, Rd, NULL, x->stage, x->room, 1, &o) && !L.n, "back from the other visit: %d", L.n);
    // a hair off the game's place is the game's place
    memcpy(p, x->t.place, 12), p[0] += 0.005f, p[2] -= 0.005f;
    CHECK(!EdcMove(&L, Rd, NULL, x->stage, x->room, 0, &x->t, p, 0) && !L.n, "a hair off: %d", L.n);
    // a room's things go back, another room's stay
    for (i = 0; i < g_nPool && !y; ++i)
        if (!g_pool[i].t.why[ED_CH_TURN] && g_pool[i].stage == x->stage && g_pool[i].room != x->room) y = &g_pool[i];
    CHECK(!EdcTurn(&L, Rd, NULL, x->stage, x->room, 0, &x->t, x->t.turn + 1, 0), "turn");
    k = L.n;
    CHECK(!EdcTurn(&L, Rd, NULL, y->stage, y->room, y->half, &y->t, y->t.turn + 1, 0), "turn in another room");
    CHECK(!EdcRoomBack(&L, y->stage, y->room) && L.n == k && EdcCount(&L, x->stage, x->room) == 1, "room back takes its own only: %d %d", L.n, k);
    // unlocked from a mate and undone: the words are the first door's again, name and all
    for (i = 0; i < g_nPool; ++i) {
        const Item *a = &g_pool[i];
        static EdsChange one[64], two[64];
        int n, j, m;
        if (a->t.kind != ED_K_DOOR || !a->t.nMates || a->t.why[ED_CH_LOCK]) continue;
        n = List(a->stage, a->room, a->half);
        for (j = 0; j < n; ++j)
            if (g_list[j].kind == ED_K_DOOR && g_list[j].n == a->t.mate[0] && strcmp(g_list[j].name, a->t.name)) break;
        if (j == n) continue;
        EdcReset(&L);
        CHECK(!EdcLock(&L, Rd, NULL, a->stage, a->room, a->half, &a->t, 1), "lock");
        m = EdcOut(&L, one, 64);
        CHECK(!EdcLock(&L, Rd, NULL, a->stage, a->room, a->half, &g_list[j], 0) && !L.n, "unlock from the mate");
        CHECK(EdcUndo(&L) && EdcOut(&L, two, 64) == m && !memcmp(one, two, m * sizeof one[0]), "undo gives the words as they were");
        return;
    }
    CHECK(0, "no swapped door with two names");
}

// the reader's judge holds even when a thing's own list says yes
static void Guard(void)
{
    int i;
    for (i = 0; i < g_nPool; ++i) {
        EdThing t = g_pool[i].t;
        if (t.kind != ED_K_DOOR || !t.nMates || t.why[ED_CH_LOCK]) continue;
        t.why[ED_CH_OPEN] = 0;
        EdcReset(&L);
        CHECK(EdcLock(&L, Rd, NULL, g_pool[i].stage, g_pool[i].room, 0, &t, 2) == EDC_READER && !L.n && !L.nSteps, "a swapped door opened");
        t.nMates = 0;
        CHECK(EdcLock(&L, Rd, NULL, g_pool[i].stage, g_pool[i].room, 0, &t, 1) == EDC_READER && !L.n, "a swapped door locked alone");
        return;
    }
    CHECK(0, "no swapped door");
}

static EdcList M;                 // v3.111.0: the list as EdcTakeIn makes it from the numbers alone
static void TakenIn(const char *what, int only)
{
    static PlcWord w[EDC_WORDS];
    static EdsChange o1[EDC_WORDS], o2[EDC_WORDS];
    int i, k, n = L.n, group = 0, words = 0, names = 0;
    memset(w, 0, sizeof w);
    for (i = 0; i < n; ++i) w[i].va = L.w[i].va, w[i].was = L.w[i].stock, w[i].now = L.w[i].now;
    for (i = n - 1; i > 0; --i) { const int j = (int)Rnd(i + 1); const PlcWord x = w[i]; w[i] = w[j], w[j] = x; }  // (any order)
    CHECK(EdcTakeIn(&M, Rd, NULL, w, n) == 1, "%s: not taken in", what);
    CHECK(M.n == n && !M.nSteps && !M.at && !EdcUndo(&M), "%s: %d of %d words, %d steps", what, M.n, n, M.nSteps);
    if (M.n != n) return;
    CHECK(EdcSum(&M) == EdcSum(&L) && EdcSumOf(w, n) == EdcSum(&L), "%s: the sum", what);
    EdcOut(&L, o1, EDC_WORDS), EdcOut(&M, o2, EDC_WORDS);
    for (i = 0; i < n; ++i) {
        words += o1[i].va != o2[i].va || memcmp(o1[i].now, o2[i].now, 4) || memcmp(o1[i].old, o2[i].old, 4) || o1[i].kind != o2[i].kind || o1[i].len != o2[i].len;
        names += o2[i].what[0] == ':' || strlen(o2[i].what) < 5;  // (a door is named from the side it is seen from, a model by its number in that visit)
        group += L.w[i].stage != M.w[i].stage || memcmp(L.w[i].room, M.w[i].room, 2) || !M.w[i].thing;
        if (group && group < 4) printf("  %s: %08X %d:%d/%d thing %08X \"%s\" is %d:%d/%d thing %08X \"%s\"\n", what, L.w[i].va, L.w[i].stage, L.w[i].room[0], L.w[i].room[1], L.w[i].thing, L.w[i].name, M.w[i].stage, M.w[i].room[0], M.w[i].room[1], M.w[i].thing, M.w[i].name), group += 4;
    }
    CHECK(!words && !names, "%s: %d words, %d names differ", what, words, names);
    CHECK(!group, "%s: a word belongs to another room", what);
    for (i = 0; i < n; ++i)
        for (k = i + 1; k < n && k < i + 60; ++k)
            if ((L.w[i].thing == L.w[k].thing) != (M.w[i].thing == M.w[k].thing)) ++group;
    CHECK(!group, "%s: %d pairs of words are grouped another way", what, group);
    CHECK(EdcCount(&L, 0, 0) == EdcCount(&M, 0, 0), "%s: %d things, taken in %d", what, EdcCount(&L, 0, 0), EdcCount(&M, 0, 0));
    if (only) return;
    for (i = 0; i < n; i += 7) {   // back to the original: the same words leave
        const int s = L.w[i].stage, r = L.w[i].room[0];
        if (!s || !r) continue;
        CHECK(EdcCount(&L, s, r) == EdcCount(&M, s, r), "%s: room %d:%d: %d and %d", what, s, r, EdcCount(&L, s, r), EdcCount(&M, s, r));
    }
    while (M.n) {
        EdcWord x;
        const int was = M.n;
        for (i = 0; i < M.n && !M.w[i].stage; ++i) {}  // (a kind's numbers belong to no room)
        if (i == M.n) break;
        x = M.w[i];
        CHECK(EdcRoomBack(&M, x.stage, x.room[0]) == EDC_OK && M.n < was, "%s: room back", what);
        if (M.n >= was) break;
    }
    for (i = 0; i < M.n; ++i) CHECK(!M.w[i].stage, "%s: %08X stays", what, M.w[i].va);
}
static void TakeIn(void)
{
    static const int levels[4] = { 0, 1, 2, 3 };
    PlcWord w;
    int round, it, i, k, m, t;
    clock_t c;
    EdcReset(&L);
    TakenIn("nothing", 0);
    for (round = 0; round < 12; ++round) {
        EdcReset(&L);
        for (it = 0; it < 20 + 60 * round; ++it) {
            const Item *x = &g_pool[Rnd(g_nPool)];
            Change(x, Rnd(8), 0);
        }
        for (k = 0; k < round; ++k) EdcNumber(&L, Rd, NULL, m = (int)Rnd(ED_TYPES), (int)Rnd(4), (int)Rnd(3), levels[Rnd(4)], 10 + (int)Rnd(300));
        Taken("to be taken in");
        TakenIn("random", 0);
    }
    c = clock();
    for (i = 0; i < 5; ++i) TakenIn("again", 1);
    printf("taken in: %d words, about %d ms\n", L.n, (int)((clock() - c) * 1000 / CLOCKS_PER_SEC / 5));
    // refused whole: a word no list may change; one of two; and the list goes on working
    memset(&w, 0, sizeof w), w.va = g_map.spot[0].va + 4u, w.was = U(w.va), w.now = w.was + 1;
    for (t = 0; t < 2; ++t) {
        CHECK(!EdcTakeIn(&M, Rd, NULL, &w, 1) && !M.n && M.mapped == 1, "a bad word was taken in");
        for (i = 0; i < g_map.spots && g_map.spot[i].twin < 0; ++i) {}
        w.va = g_map.spot[i].va, w.was = U(w.va), w.now = w.was == 1 ? 2 : 1;  // (its twin is not there)
    }
    CHECK(!EdcTakeIn(&M, Rd, NULL, g_w, EDC_WORDS + 1) && !M.n, "too many");
    for (i = 0; i < g_nPool; ++i) { memcpy(&L, &M, sizeof L); if (!Change(&g_pool[i], 0, 0) && L.n) break; }
    CHECK(L.n > 0, "the list does not work after a refusal");
}
// ---------------------------------------------------------------- v3.113.0: new enemies and pickups
static unsigned g_taken[2];  // [sort]: the slots whose bit is set
static int Bit(void *ctx, int sort, int world, int room, int slot)
{
    (void)ctx, (void)world, (void)room;
    return (int)(g_taken[sort] >> slot & 1u);
}
static unsigned g_draw;
static unsigned Draw(void *ctx) { (void)ctx; return g_draw++ ? 0x77u : 0u; }
static unsigned Never(void *ctx) { (void)ctx; return 0u; }
#define E(w) EDC_OF_EDN(w)
static void Is(int got, int want, const char *what) { CHECK(got == want && (!want || Sentence(want)), "%s: %d (%s), want %d", what, got, got > 0 && got < EDC_N ? kEdcWhy[got] : "", want); }
static NthThing Got(int stage, int room, int sort, int slot)
{
    NthThing t;
    memset(&t, 0, sizeof t);
    CHECK(EdnRead(&L, stage, room, sort, slot, &t), "not there: %d:%d %d %d", stage, room, sort, slot);
    return t;
}
static int Add(int stage, int room, int sort, int what, int *slot)
{
    const float at[3] = { 100, -1250, 3480 };
    return EdnAdd(&L, stage, room, sort, what, at, 0, NULL, NULL, slot);
}
// v3.120.0 GHOST: the victims: their names, their line in the panel, and no two of two worlds with one room number and slot
static int NoSlot1(void *ctx, int sort, int world, int room, int slot) { (void)ctx, (void)sort, (void)world, (void)room; return slot == 1; }
static void TestGhosts(void)
{
    static EdThing w[8];
    static NthList one;
    static EdcList mine;
    EdpRow r[16];
    NthThing a;
    const float at[3] = { 100, 0, 200 };
    const int ghost = EDN_WHAT_OF(11, 0), dog = EDN_WHAT_OF(10, 0);
    int n, k, slot, s2, e, seen = 0;
    EdcReset(&L), EdcMap(&L, Rd, NULL);
    // through all kinds and back to the first: each of the six once
    Add(2, 6, NTH_ENEMY, dog, &slot), EdListNew(one.t, EdnRoom(&L, 2, 6, one.t, NTH_MAX), 2, 6, 0, ED_OK, w, 8), g_edpWall = NULL;
    for (k = 0; k < NTH_KINDS; ++k) {
        CHECK(!EdpStep(&L, Rd, NULL, 2, 6, 0, &w[0], 0, EDP_ID_KIND, 1, 0) && !g_edpNoGhost, "a kind"); a = Got(2, 6, NTH_ENEMY, 1);
        n = EdpRows(&L, Rd, NULL, 2, 6, 0, &w[0], 0, r, 16);
        if (NthIsGhost(&a)) {
            ++seen;
            CHECK((!NthNamedKind(a.type, a.look) || strstr("Cynthia Jasper Richard Andrew", r[1].value) != NULL) && r[4].id == EDP_ID_VISIT, "v3.122.0 ANYGHOST: no line about the story: %s: %s", r[1].value, r[4].name);
            CHECK(r[1].id == EDP_ID_KIND && (NthNamedKind(a.type, a.look) || !strncmp(r[1].value, "Victim ", 7)) && r[2].kind == EDP_TEXT && !strcmp(r[2].name, "This ghost never dies:") && !strcmp(r[3].name, "a Sword of Obedience holds it down"), "its line: %s %s", r[1].value, r[2].name);
        } else for (e = 0; e < n; ++e) CHECK(!strstr(r[e].name, "never dies"), "no ghost, no line");
        if (a.type == 10 && !a.look) break;
    }
    CHECK(seen == 10 && a.type == 10, "ten ghosts: %d", seen);
    // the slot: a new enemy keeps out of the number of another world's ghost, as long as there is another; without ghosts as ever
    EdcReset(&L), Add(2, 6, NTH_ENEMY, dog, &slot), Add(3, 6, NTH_ENEMY, dog, &s2); CHECK(slot == 1 && s2 == 1, "no ghosts: the lowest: %d %d", slot, s2);
    EdcReset(&L), Add(2, 6, NTH_ENEMY, ghost, &slot), Add(3, 6, NTH_ENEMY, dog, &s2); CHECK(slot == 1 && s2 == 2, "beside a ghost's number: %d", s2);
    CHECK(!Add(3, 6, NTH_ITEM, 9, &s2) && s2 == 1 && !Add(3, 7, NTH_ENEMY, ghost, &s2) && s2 == 1 && !Add(2, 6, NTH_ENEMY, ghost, &s2) && s2 == 2, "a pickup, another room, its own world: the lowest");
    CHECK(!EdnAdd(&L, 5, 6, NTH_ENEMY, ghost, at, 0, NoSlot1, NULL, &s2) && s2 == 3, "past the spent and the taken: %d", s2);
    // a dog in the ghost's number cannot be one: passed over, with a word
    EdcReset(&L), Add(3, 6, NTH_ENEMY, dog, &slot), Add(2, 6, NTH_ENEMY, dog, &slot); CHECK(!EdnKind(&L, 2, 6, NTH_ENEMY, 1, ghost), "world 2's becomes one");
    CHECK(EdnKind(&L, 3, 6, NTH_ENEMY, 1, EDN_WHAT_OF(13, 1)) == EDC_OF_EDN(EDN_TWIN) && Got(3, 6, NTH_ENEMY, 1).type == 10, "world 3's not: %s", kEdcWhy[EDC_OF_EDN(EDN_TWIN)]);
    EdListNew(one.t, EdnRoom(&L, 3, 6, one.t, NTH_MAX), 3, 6, 0, ED_OK, w, 8);
    for (k = 0, e = 0; k < NTH_KINDS; ++k) {
        CHECK(!EdpStep(&L, Rd, NULL, 3, 6, 0, &w[0], 0, EDP_ID_KIND, k & 8 ? -1 : 1, 0), "a kind");
        e |= g_edpNoGhost;
        CHECK(!NthGhostKind(Got(3, 6, NTH_ENEMY, 1).type), "passed over");
    }
    CHECK(e, "and said");
    CHECK(EdnNthList(&L, 0, &one) && one.n == 2 && !EdnAway(&L, 2, 6, NTH_ENEMY, 1) && !EdnKind(&L, 3, 6, NTH_ENEMY, 1, ghost), "with the other gone it can be one");
    // all eight numbers are another world's ghosts': a dog still can be put there, a ghost not
    EdcReset(&L);
    for (k = 0; k < 8; ++k) CHECK(!Add(2, 6, NTH_ENEMY, ghost, &slot), "eight");
    CHECK(Add(3, 6, NTH_ENEMY, ghost, &s2) == EDC_OF_EDN(EDN_TWIN) && !Add(3, 6, NTH_ENEMY, dog, &s2) && s2 == 1, "a dog: %d", s2);
    // "Add to it": mine gets another number when the other pack has a ghost of another world there
    EdcReset(&L), Add(3, 6, NTH_ENEMY, ghost, &slot), mine = L, EdcReset(&L), Add(2, 6, NTH_ENEMY, ghost, &slot);
    e = EdcJoin(&L, &mine, NULL, NULL); CHECK(!e && EdnNthList(&L, 0, &one) && one.n == 2 && Got(2, 6, NTH_ENEMY, 1).type == 11 && Got(3, 6, NTH_ENEMY, 2).type == 11, "joined: %s", kEdcWhy[e]);
    EdcReset(&L), Add(3, 6, NTH_ENEMY, dog, &slot), mine = L, EdcReset(&L), Add(2, 6, NTH_ENEMY, ghost, &slot);
    e = EdcJoin(&L, &mine, NULL, NULL); CHECK(!e && Got(3, 6, NTH_ENEMY, 1).type == 10, "a dog keeps its number");
    EdcReset(&L), Add(3, 6, NTH_ENEMY, ghost, &slot), mine = L, EdcReset(&L);
    for (k = 0; k < 8; ++k) Add(2, 6, NTH_ENEMY, ghost, &slot);
    CHECK(EdcJoin(&L, &mine, NULL, NULL) == EDC_OF_EDN(EDN_TWIN), "no number is left");
}
// v3.121.0 NAMED: Cynthia, Jasper and Richard: one of each in a room: Add, the Kind row, "Add to it"
static void TestNamed(void)
{
    static const int who[4] = { EDN_WHAT_OF(12, 0), EDN_WHAT_OF(13, 0), EDN_WHAT_OF(15, 0), EDN_WHAT_OF(14, 0) };  // v3.122.0 ANYGHOST: + Andrew
    static EdThing w[8];
    static NthList one;
    static EdcList mine;
    const int no = EDC_OF_EDN(EDN_NAMED), dog = EDN_WHAT_OF(10, 0);
    const float at[3] = { 5, 0, 6 };
    int i, k, e, slot, s2, seen;
    CHECK(!strcmp(kEdcWhy[no], "Only one of this ghost can be in a room") && !strcmp(kEdnWhy[EDN_NAMED], kEdcWhy[no]) && EDC_N == no + 1, "its sentence: %s", kEdcWhy[no]);
    for (i = 0; i < 4; ++i) {
        EdcReset(&L), EdcMap(&L, Rd, NULL);
        CHECK(!Add(2, 6, NTH_ENEMY, who[i], &slot) && slot == 1 && Add(2, 6, NTH_ENEMY, who[i], &s2) == no, "%d: a second", i);
        CHECK(!Add(2, 7, NTH_ENEMY, who[i], &s2) && !Add(3, 7, NTH_ENEMY, who[i], &s2) && !Add(2, 6, NTH_ENEMY, who[(i + 1) % 4], &s2), "%d: other rooms, another one", i);
        CHECK(!EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0) && !EdnVisit(&L, 2, 6, NTH_ENEMY, 1, 1), "%d: itself is no second", i);
        CHECK(!Add(2, 6, NTH_ENEMY, dog, &slot) && EdnVisit(&L, 2, 6, NTH_ENEMY, slot, 2) == EDC_OK && EdnKind(&L, 2, 6, NTH_ENEMY, slot, who[i]) == no && Got(2, 6, NTH_ENEMY, slot).type == 10, "%d: nor for the other visit", i);
        // the Kind row passes it over and says so, both ways; the other two are offered
        EdcReset(&L), Add(2, 6, NTH_ENEMY, dog, &slot), Add(2, 6, NTH_ENEMY, who[i], &s2), EdListNew(one.t, EdnRoom(&L, 2, 6, one.t, NTH_MAX), 2, 6, 0, ED_OK, w, 8), g_edpWall = NULL;
        for (e = 0; e < 2; ++e) {
            for (k = seen = s2 = 0; k < NTH_KINDS; ++k) {
                NthThing a;
                CHECK(!EdpStep(&L, Rd, NULL, 2, 6, 0, &w[0], 0, EDP_ID_KIND, e ? -1 : 1, 0), "a kind"); a = Got(2, 6, NTH_ENEMY, 1);
                seen += NthNamedKind(a.type, a.look), s2 += g_edpNoNamed;
                CHECK(EDN_WHAT_OF(a.type, a.look) != who[i] && !g_edpNoGhost, "passed over");
                if (a.type == 10 && !a.look) break;
            }
            CHECK(seen == 3 && s2 == 1 && k < NTH_KINDS, "%d: %d others, said %d times", i, seen, s2);
        }
        CHECK(EdnNthList(&L, 0, &one) && one.n == 2 && !EdnAway(&L, 2, 6, NTH_ENEMY, 2) && !EdnKind(&L, 2, 6, NTH_ENEMY, 1, who[i]), "%d: with it gone the dog can be it", i);
        // "Add to it": both have one there, in one slot or in two; exactly alike it is one; the other pack's is elsewhere: joined
        EdcReset(&L), Add(2, 6, NTH_ENEMY, who[i], &slot), mine = L;
        CHECK(!EdcJoin(&L, &mine, NULL, NULL) && EdnNthList(&L, 0, &one) && one.n == 1, "%d: alike", i);
        EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0); CHECK(EdcJoin(&L, &mine, NULL, NULL) == no, "%d: one slot", i);
        EdcReset(&L), Add(2, 6, NTH_ENEMY, dog, &slot), Add(2, 6, NTH_ENEMY, who[i], &slot); CHECK(slot == 2 && EdcJoin(&L, &mine, NULL, NULL) == no, "%d: two slots", i);
        EdcReset(&L), Add(2, 6, NTH_ENEMY, dog, &slot), Add(2, 6, NTH_ENEMY, who[i], &slot), EdnAway(&L, 2, 6, NTH_ENEMY, 1);
        CHECK(slot == 2 && EdcJoin(&L, &mine, NULL, NULL) == no, "%d: my slot is free, theirs is another", i);
        EdcReset(&L), Add(2, 7, NTH_ENEMY, who[i], &slot), Add(2, 6, NTH_ENEMY, dog, &slot);
        e = EdcJoin(&L, &mine, NULL, NULL); CHECK(!e && EdnNthList(&L, 0, &one) && one.n == 3 && EDN_WHAT_OF(Got(2, 6, NTH_ENEMY, 2).type, 0) == who[i], "%d: joined: %s", i, kEdcWhy[e]);
    }
    CHECK(Add(2, 3, NTH_ENEMY, who[0], &slot) == EDC_OF_EDN(EDN_KINDROOM) && Add(2, 6, NTH_ENEMY, EDN_WHAT_OF(14, 1), &slot) == EDC_OF_EDN(EDN_KIND), "2:3; no second look of Andrew");
}
// v3.115.0 X3: the kinds that ask for more: a wall, a room
static int g_noWall, g_wallAsks;
static float g_wallFoot[3];
static int OneWall(const float *foot, float *place, float *turn)
{
    ++g_wallAsks, memcpy(g_wallFoot, foot, 12);
    if (g_noWall) return 0;
    place[0] = 500.4f, place[1] = foot[1] - 200.0f, place[2] = foot[2] + 10.0f, *turn = -1.5707963f;
    return 1;
}
static void TestWallKind(void)
{
    static EdThing w[8];
    static NthList one;
    EdpRow r[16];
    NthThing a, b;
    int n, k, slot, steps;
#define KIND(st, rm, dir) CHECK(!EdpStep(&L, Rd, NULL, st, rm, 0, &w[0], 0, EDP_ID_KIND, dir, 0), "a kind")
    EdcReset(&L), EdcMap(&L, Rd, NULL);
    Add(2, 6, NTH_ENEMY, EDN_WHAT_OF(3, 0), &slot), EdListNew(one.t, EdnRoom(&L, 2, 6, one.t, NTH_MAX), 2, 6, 0, ED_OK, w, 8);
    g_edpWall = NULL; KIND(2, 6, 1); CHECK(Got(2, 6, NTH_ENEMY, 1).type == 7 && g_edpNoWall, "nobody to find a wall: passed over");
    KIND(2, 6, -1); CHECK(Got(2, 6, NTH_ENEMY, 1).type == 3 && g_edpNoWall, "and back");
    g_edpWall = OneWall, g_noWall = 1, g_wallAsks = 0; KIND(2, 6, 1); CHECK(Got(2, 6, NTH_ENEMY, 1).type == 7 && g_edpNoWall && g_wallAsks == 1, "no wall");
    KIND(2, 6, -1); g_noWall = 0, a = Got(2, 6, NTH_ENEMY, 1), steps = L.nSteps; KIND(2, 6, 1); b = Got(2, 6, NTH_ENEMY, 1);
    CHECK(b.type == 5 && !b.look && b.x == 500 && b.y == a.y - 200 && b.z == a.z + 10 && b.turn == 270 && !g_edpNoWall && L.nSteps == steps + 1, "on the wall: %d %d %d, %d", b.x, b.y, b.z, b.turn);
    CHECK(g_wallFoot[0] == (float)a.x && g_wallFoot[1] == (float)a.y && g_wallFoot[2] == (float)a.z, "asked from where it stood");
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &w[0], 0, r, 16);
    for (k = 0; k < n; ++k) CHECK(r[k].id != EDP_ID_TURN, "no row to turn him");
    CHECK(n == 4 && !EdpStep(&L, Rd, NULL, 2, 6, 0, &w[0], 0, EDP_ID_TURN, 1, 0) && Got(2, 6, NTH_ENEMY, 1).turn == 270, "and no turn");
    KIND(2, 6, 1); b = Got(2, 6, NTH_ENEMY, 1);
    CHECK(b.type == 7 && !b.look && b.x == 410 && b.y == a.y && b.z == a.z + 10 && b.turn == 270, "the next one stands before the wall: %d %d %d", b.x, b.y, b.z);
    CHECK(EdcUndo(&L) && Got(2, 6, NTH_ENEMY, 1).type == 5 && EdcUndo(&L), "two steps"); b = Got(2, 6, NTH_ENEMY, 1);
    CHECK(!NthCompare(&a, &b) && b.type == 3 && b.x == a.x && b.y == a.y && b.turn == a.turn, "each is one step back");
    {                                          // a hold is one step, place and turn
        const float p[3] = { 1, 2, 3 }, q[3] = { 4, 5, 6 };
        steps = L.nSteps, k = L.at;
        CHECK(!EdnStand(&L, 2, 6, NTH_ENEMY, 1, -1, p, 1.0f, 0) && !EdnStand(&L, 2, 6, NTH_ENEMY, 1, -1, q, 2.0f, 1) && L.at == k + 1, "one step");
        b = Got(2, 6, NTH_ENEMY, 1); CHECK(b.x == 4 && b.z == 6 && b.turn == 115 && b.type == 3, "the last of it, turn %d", b.turn);
        CHECK(EdnStand(&L, 2, 6, NTH_ENEMY, 2, -1, p, 0, 0) == EDC_OF_EDN(EDN_GONE) && EdnStand(&L, 2, 6, NTH_ENEMY, 1, EDN_WHAT_OF(6, 1), p, 0, 0) == EDC_OF_EDN(EDN_KIND), "refused");
    }
    CHECK(EdnKind(&L, 2, 6, NTH_ENEMY, 1, EDN_WHAT_OF(6, 0)) == EDC_OF_EDN(EDN_KINDROOM) && !strcmp(kEdcWhy[EDC_OF_EDN(EDN_KINDROOM)], "This kind of enemy cannot be in this room"), "no Wheelchair here");
    EdcReset(&L), g_edpWall = NULL;
    CHECK(!Add(5, 17, NTH_ENEMY, EDN_WHAT_OF(3, 0), &slot), "room 5:17"); EdListNew(one.t, EdnRoom(&L, 5, 17, one.t, NTH_MAX), 5, 17, 0, ED_OK, w, 8);
    KIND(5, 17, 1); CHECK(Got(5, 17, NTH_ENEMY, 1).type == 6 && !Got(5, 17, NTH_ENEMY, 1).look, "a Wheelchair");
#undef KIND
}
static int Closed(int *stage)  // a room that takes no new enemies
{
    int w, r;
    for (w = 2; w <= 8; ++w)
        for (r = 1; r < NTH_ROOMS; ++r)
            if (NthRoomOk(w, r, 0) && !NthEnemyRoomOk(w, r, 0)) {
                *stage = w;
                return r;
            }
    return 0;
}
static const char *Val(const EdpRow *r, int n, int id) { const EdpRow *x = Row(r, n, id); return x ? x->value : "-"; }
static void New(void)
{
    static NthList all, back;
    static EdThing th[40];
    EdpRow r[16];
    NthThing t;
    float at[3] = { 100.4f, -1250.0f, 3480.6f };
    int slot = 0, i, n, m, stage, room;

    EdcReset(&L);
    CHECK(EdcMap(&L, Rd, NULL), "map again");
    for (i = 0; i < NTH_ITEMS; ++i) CHECK(!strcmp(EdItemNameOf(kNthItems[i].item), kNthItems[i].name), "item %d has two names", kNthItems[i].item);
    g_draw = 0;
    CHECK(EdnId(0, Draw, NULL) == 0x77u && g_draw == 2 && EdnId(5, Draw, NULL) == 5 && g_draw == 2 && EdnId(0, Never, NULL) == 1, "the id");

    // add, read, name, one step with its first drag
    Is(EdnAdd(&L, 2, 6, NTH_ENEMY, EDN_DEF_ENEMY, at, EDC_PI / 2, NULL, NULL, &slot), 0, "add");
    t = Got(2, 6, NTH_ENEMY, 1);
    CHECK(slot == 1 && t.type == 10 && !t.look && !t.visit && t.x == 100 && t.y == -1250 && t.z == 3481 && t.turn == 90, "as added %d %d %d %d %d", slot, t.x, t.y, t.z, t.turn);
    CHECK(EdcCount(&L, 2, 6) == 1 && EdcCount(&L, 0, 0) == 1 && !EdcCount(&L, 2, 4) && L.nSteps == 1, "count");
    CHECK(EdcOut(&L, g_out, EDC_WORDS) == L.n && !strcmp(g_out[0].what, "New Sniffer Dog: added") && g_out[0].kind == EDS_NEW && g_out[0].len == 4, "what %s", g_out[0].what);
    Taken("one new");
    at[0] = 500, Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 1), 0, "drag");
    at[0] = 900, Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 1), 0, "drag on");
    CHECK(L.nSteps == 1 && EdcUndo(&L) && !L.n, "adding and first drag are one step");
    CHECK(EdcAgain(&L) && Got(2, 6, NTH_ENEMY, 1).x == 900, "again");
    at[0] = 800, Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0), 0, "a later move");
    at[0] = 700, Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 1), 0, "its drag");
    CHECK(L.nSteps == 2, "steps %d", L.nSteps);
    Is(EdnTurn(&L, 2, 6, NTH_ENEMY, 1, -90, 0), 0, "turn");
    CHECK(Got(2, 6, NTH_ENEMY, 1).turn == 270 && L.nSteps == 3, "turned");
    Is(EdnKind(&L, 2, 6, NTH_ENEMY, 1, EDN_WHAT_OF(3, 0)), 0, "kind");
    CHECK(Got(2, 6, NTH_ENEMY, 1).type == 3 && EdcOut(&L, g_out, EDC_WORDS) > 0 && !strcmp(g_out[0].what, "New Hummer: added"), "now %s", g_out[0].what);
    Is(EdnKind(&L, 2, 6, NTH_ENEMY, 1, EDN_WHAT_OF(4, 0)), E(EDN_KIND), "no such kind");
    Is(EdnKind(&L, 2, 6, NTH_ENEMY, 1, -1), E(EDN_KIND), "kind -1");
    Is(EdnVisit(&L, 2, 6, NTH_ENEMY, 1, 2), 0, "visit");
    CHECK(Got(2, 6, NTH_ENEMY, 1).visit == 2, "second");
    Is(EdnVisit(&L, 2, 6, NTH_ENEMY, 1, 3), E(EDN_BADVISIT), "visit 3");
    Is(EdnVisit(&L, 2, 6, NTH_ENEMY, 1, 256), E(EDN_BADVISIT), "visit 256");
    at[0] = at[1] = at[2] = 0;
    Is(EdnVisit(&L, 2, 6, NTH_ENEMY, 1, 0), 0, "both");
    Is(EdnTurn(&L, 2, 6, NTH_ENEMY, 1, 360, 0), 0, "turn 0");
    Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0), 0, "to 0");
    t = Got(2, 6, NTH_ENEMY, 1);
    CHECK(L.n == 1 && !t.visit && !t.x && !t.y && !t.z && !t.turn && t.type == 3, "only what it is stays: %d", L.n);
    Taken("zeros");
    at[0] = F(0x7FC00000u), Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0), EDC_NUMBER, "not a number");
    at[0] = 100001.0f, Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0), EDC_NUMBER, "outside");
    at[0] = -100000.0f, Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0), 0, "the edge");
    Is(EdnAway(&L, 2, 6, NTH_ENEMY, 1), 0, "away");
    CHECK(!L.n && !EdcCount(&L, 0, 0), "gone");
    Is(EdnAway(&L, 2, 6, NTH_ENEMY, 1), E(EDN_GONE), "away twice");
    Is(EdnKind(&L, 2, 6, NTH_ENEMY, 1, EDN_DEF_ENEMY), E(EDN_GONE), "kind of nothing");
    Is(EdnVisit(&L, 2, 6, NTH_ENEMY, 1, 1), E(EDN_GONE), "visit of nothing");
    Is(EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 0), E(EDN_GONE), "place of nothing");
    Is(EdnTurn(&L, 2, 6, NTH_ENEMY, 1, 1, 0), E(EDN_GONE), "turn of nothing");
    CHECK(EdcUndo(&L) && Got(2, 6, NTH_ENEMY, 1).x == -100000, "undo of away");

    // not wanted after all
    EdcReset(&L);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot);
    at[0] = 5, at[1] = 6, at[2] = 7, EdnPlace(&L, 2, 6, NTH_ENEMY, 1, at, 1);
    Is(EdnCancel(&L, 2, 6, NTH_ENEMY, 1), 0, "cancel");
    CHECK(!L.n && !L.nSteps && !L.nEnt && !EdcAgain(&L) && !EdcUndo(&L), "cancel leaves no step");
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), Add(2, 6, NTH_ITEM, 9, &slot);
    Is(EdnCancel(&L, 2, 6, NTH_ENEMY, 1), 0, "cancel of an older one");
    CHECK(EdcCount(&L, 2, 6) == 1 && L.nSteps == 3 && EdcUndo(&L) && EdcCount(&L, 2, 6) == 2, "it is a step of its own");
    EdcReset(&L);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), Add(2, 6, NTH_ITEM, 9, &slot), EdcUndo(&L);
    Is(EdnCancel(&L, 2, 6, NTH_ENEMY, 1), 0, "cancel behind an undo");
    CHECK(!L.n && L.nSteps == 2, "not the add-step any more: %d", L.nSteps);
    EdcReset(&L);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), EdnTurn(&L, 2, 6, NTH_ENEMY, 1, 90, 0);
    Is(EdnCancel(&L, 2, 6, NTH_ENEMY, 1), 0, "cancel after a turn");
    CHECK(!L.n && L.nSteps == 3, "turn kept as a step: %d", L.nSteps);

    EdcReset(&L);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), EdnKind(&L, 2, 6, NTH_ENEMY, 1, EDN_WHAT_OF(2, 0));
    Is(EdnCancel(&L, 2, 6, NTH_ENEMY, 1), 0, "cancel after a change of kind");
    CHECK(!L.n && L.nSteps == 3, "a change of kind is not the adding: %d %d", L.n, L.nSteps);
    // a list that is not whole is not read
    EdcReset(&L);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot);
    for (i = 0; i < L.n && L.w[i].va != EdnVa(NTH_ENEMY, 2, 6, 1, EDN_Z); ++i) {}
    CHECK(i < L.n && EdnNthList(&L, 1, &all) && all.n == 1, "whole");
    L.w[i].now = 200000u;
    CHECK(!EdnNthList(&L, 1, &all), "a number outside the limits");

    // slots
    EdcReset(&L);
    g_taken[NTH_ENEMY] = 1u << 1 | 1u << 3, g_taken[NTH_ITEM] = 0;
    Is(EdnAdd(&L, 2, 6, NTH_ENEMY, EDN_DEF_ENEMY, at, 0, Bit, NULL, &slot), 0, "bit");
    CHECK(slot == 2, "the set bit is passed over: %d", slot);
    Is(EdnAdd(&L, 2, 6, NTH_ENEMY, EDN_DEF_ENEMY, at, 0, Bit, NULL, &slot), 0, "bit 2");
    CHECK(slot == 4, "next free: %d", slot);
    Is(EdnAdd(&L, 2, 6, NTH_ITEM, 9, at, 0, Bit, NULL, &slot), 0, "items have bits of their own");
    CHECK(slot == 1, "item slot %d", slot);
    g_taken[NTH_ENEMY] = 0x1FEu;
    Is(EdnAdd(&L, 2, 6, NTH_ENEMY, EDN_DEF_ENEMY, at, 0, Bit, NULL, &slot), E(EDN_SPENT), "all bits set");
    CHECK(!slot, "no slot");
    g_taken[NTH_ENEMY] = 0;
    for (i = 0; i < 6; ++i) Is(Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), 0, "up to 8");
    CHECK(EdcCount(&L, 2, 6) == 9, "8 and a pickup: %d", EdcCount(&L, 2, 6));
    n = L.nSteps;
    Is(Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), E(EDN_FULL8E), "the ninth");
    CHECK(L.nSteps == n && !slot, "refused: no step");
    for (i = 0; i < 7; ++i) Is(Add(2, 6, NTH_ITEM, 1 + i % 5, &slot), 0, "pickups up to 8");
    Is(Add(2, 6, NTH_ITEM, 9, &slot), E(EDN_FULL8I), "the ninth pickup");
    Is(Add(2, 4, NTH_ITEM, 9, &slot), 0, "another room");
    Taken("full room");
    CHECK(EdnRoom(&L, 2, 6, all.t, NTH_MAX) == 16 && EdnRoom(&L, 0, 0, all.t, NTH_MAX) == 17 && EdnRoom(&L, 2, 4, all.t, NTH_MAX) == 1 && all.t[0].room == 4 && EdnRoom(&L, 2, 6, all.t, 3) == 3, "rooms");

    // why not
    EdcReset(&L);
    Is(Add(1, 6, NTH_ITEM, 9, &slot), E(EDN_302), "302");
    Is(Add(10, 6, NTH_ITEM, 9, &slot), E(EDN_302), "302 too");
    Is(Add(9, 6, NTH_ITEM, 9, &slot), E(EDN_WORLD), "world 9");
    Is(Add(0, 6, NTH_ITEM, 9, &slot), E(EDN_WORLD), "world 0");
    Is(Add(2, 0, NTH_ITEM, 9, &slot), E(EDN_ROOM), "room 0");
    Is(Add(2, 49, NTH_ITEM, 9, &slot), E(EDN_ROOM), "no room 49");
    Is(Add(2, 6, NTH_ITEM, 6, &slot), E(EDN_KIND), "item 6");
    Is(Add(2, 6, NTH_ENEMY, 9, &slot), E(EDN_KIND), "kind 9");
    Is(Add(2, 6, 2, 9, &slot), E(EDN_KIND), "no sort");
    at[0] = F(0x7FC00000u), Is(EdnAdd(&L, 2, 6, NTH_ITEM, 9, at, 0, NULL, NULL, &slot), EDC_NUMBER, "no place");
    at[0] = 0, Is(EdnAdd(&L, 2, 6, NTH_ITEM, 9, at, F(0x7FC00000u), NULL, NULL, &slot), EDC_NUMBER, "no turn");
    CHECK(!L.n && !L.nSteps, "refused: nothing");
    room = Closed(&stage);
    CHECK(room, "a closed room");
    Is(Add(stage, room, NTH_ENEMY, EDN_DEF_ENEMY, &slot), E(EDN_CLOSED), "closed");
    Is(Add(stage, room, NTH_ITEM, 9, &slot), 0, "pickups in a closed room");
    // the editor counts on this: no room is there on one visit only
    for (stage = 2; stage <= 5; ++stage)
        for (room = 1; room < NTH_ROOMS; ++room) CHECK(NthRoomOk(stage, room, 1) == NthRoomOk(stage, room, 2), "%d:%d differs by visit", stage, room);

    // the whole pack is full
    memset(&all, 0, sizeof all);
    for (stage = 2; stage <= 8 && all.n < NTH_MAX; ++stage)
        for (room = 1; room < NTH_ROOMS && all.n < NTH_MAX; ++room)
            if (NthRoomOk(stage, room, 0))
                for (i = 1; i <= 8 && all.n < NTH_MAX; ++i) {
                    NthThing *h = &all.t[all.n++];
                    h->sort = NTH_ITEM, h->world = (unsigned char)stage, h->room = (unsigned char)room, h->slot = (unsigned char)i, h->item = 9, h->x = i;
                }
    CHECK(all.n == NTH_MAX, "made %d", all.n);
    EdcReset(&L);
    CHECK(EdcMap(&L, Rd, NULL) && EdnTakeIn(&L, &all) && !L.nSteps && !EdcUndo(&L), "256 taken in");
    CHECK(EdnNthList(&L, 9, &back) && back.n == all.n && back.id == 9 && !memcmp(back.t, all.t, (size_t)all.n * sizeof all.t[0]), "the same list back");
    CHECK(EdnSumOf(&all) == EdcSum(&L) && EdnSumOf(&all) != 0 && EdcCount(&L, 0, 0) == NTH_MAX, "sum and count");
    Taken("256");
    Is(Add(8, 1, NTH_ENEMY, EDN_DEF_ENEMY, &slot), NthEnemyRoomOk(8, 1, 0) ? E(EDN_FULL) : E(slot), "257th");
    EdcJudge(&L);

    // a pack's numbers, then its new things: both stay
    {
        const Item *x = Movable(0, ED_F_CAREFUL | ED_F_WALL);
        PlcWord w[8];
        float p[3];
        unsigned long long sum;
        EdcReset(&L);
        CHECK(EdcMap(&L, Rd, NULL), "map");
        memcpy(p, x->t.place, 12), p[0] += 100;
        Is(EdcMove(&L, Rd, NULL, x->stage, x->room, x->half, &x->t, p, 0), 0, "stock move");
        for (i = 0, n = 0; i < L.n && n < 8; ++i) w[n].va = L.w[i].va, w[n].was = L.w[i].stock, w[n].now = L.w[i].now, w[n++].line = 0;
        sum = EdcSumOf(w, n);
        CHECK(EdcTakeIn(&L, Rd, NULL, w, n), "take in");
        all.n = 3;
        CHECK(EdnTakeIn(&L, &all) && EdcSum(&L) == sum + EdnSumOf(&all) && L.n > n && EdcCount(&L, 0, 0) == 4, "both");
        CHECK(EdnTakeIn(&L, &all) && EdcSum(&L) == sum + EdnSumOf(&all), "twice is once");
        all.t[2].turn = 360;
        CHECK(!EdnTakeIn(&L, &all) && EdcSum(&L) == sum && L.n == n, "a bad one: none of them");
        all.t[2].turn = 0, all.t[2].item = 6;
        CHECK(!EdnTakeIn(&L, &all) && L.n == n, "a bad item");
        all.t[2].item = 9;
        all.n = NTH_MAX + 1;
        CHECK(!EdnTakeIn(&L, &all), "too many");
        all.n = 3;
        EdnTakeIn(&L, &all);
        all.n = 2;
        CHECK(EdnTakeIn(&L, &all) && EdcSum(&L) == sum + EdnSumOf(&all), "fewer: the others are gone");
        Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot);
        CHECK(L.nSteps == 1 && EdnTakeIn(&L, &all) && !L.nSteps && !L.at && !L.nEnt && !EdcUndo(&L), "taken in: nothing to undo");
        all.n = 3;
        EdnTakeIn(&L, &all);
        CHECK(EdcRoomBack(&L, 2, all.t[0].room) == 0 && EdnRoom(&L, 2, all.t[0].room, back.t, NTH_MAX) == 0 && L.n == (x->stage == 2 && x->room == all.t[0].room ? 0 : n), "room back takes the new ones: %d", L.n);
    }

    // the list's entries and the old calls on them
    EdcReset(&L);
    EdcMap(&L, Rd, NULL);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), Add(2, 6, NTH_ITEM, 9, &slot);
    m = EdListNew(all.t, EdnRoom(&L, 2, 6, all.t, NTH_MAX), 2, 6, 0, ED_OK, th, 40);
    CHECK(m == 2 && !strcmp(th[0].name, "New Sniffer Dog 1") && !strcmp(th[1].name, "New Nutrition Drink 1"), "entries %d %s %s", m, th[0].name, th[1].name);
    CHECK(EdnSortOf(&th[0]) == NTH_ENEMY && EdnSortOf(&th[1]) == NTH_ITEM && EdnSlotOf(&th[0]) == 1 && EdnSlotOf(&th[1]) == 1, "whose");
    at[0] = 11, at[1] = 22, at[2] = 33;
    Is(EdcMove(&L, Rd, NULL, 2, 6, 0, &th[0], at, 0), 0, "move by the old call");
    Is(EdcTurn(&L, Rd, NULL, 2, 6, 0, &th[0], -EDC_PI / 2, 0), 0, "turn by the old call");
    t = Got(2, 6, NTH_ENEMY, 1);
    CHECK(t.x == 11 && t.y == 22 && t.z == 33 && t.turn == 270, "%d %d %d %d", t.x, t.y, t.z, t.turn);
    Is(EdcTurn(&L, Rd, NULL, 2, 6, 0, &th[0], F(0x7FC00000u), 0), EDC_NUMBER, "no turn");
    Is(EdcItem(&L, Rd, NULL, 2, 6, 0, &th[1], 11), 0, "item by the old call");
    CHECK(Got(2, 6, NTH_ITEM, 1).item == 11, "the item");
    Is(EdcItem(&L, Rd, NULL, 2, 6, 0, &th[1], 7), EDC_ITEM, "item 7");
    Is(EdcItem(&L, Rd, NULL, 2, 6, 0, &th[0], 9), ED_W_ONLYPICKUP, "a dog holds nothing");
    Is(EdcLock(&L, Rd, NULL, 2, 6, 0, &th[0], 1), ED_W_ONLYDOOR, "a dog is no door");
    n = L.nSteps;
    Is(EdcBack(&L, Rd, NULL, 2, 6, 0, &th[0]), 0, "back");
    Is(EdcAway(&L, Rd, NULL, 2, 6, 0, &th[0], 0), 0, "bring");
    CHECK(L.nSteps == n && EdcCount(&L, 2, 6) == 2, "back and bring change nothing");
    Is(EdcAway(&L, Rd, NULL, 2, 6, 0, &th[1], 1), 0, "away by the old call");
    CHECK(EdcCount(&L, 2, 6) == 1, "gone");
    EdcUndo(&L);
    m = EdListNew(all.t, EdnRoom(&L, 2, 6, all.t, NTH_MAX), 2, 6, 0, ED_W_PACK, th, 40);
    Is(EdcMove(&L, Rd, NULL, 2, 6, 0, &th[0], at, 0), ED_W_PACK, "another pack's: move");
    Is(EdcTurn(&L, Rd, NULL, 2, 6, 0, &th[0], 1, 0), ED_W_PACK, ".. turn");
    Is(EdcAway(&L, Rd, NULL, 2, 6, 0, &th[0], 1), ED_W_PACK, ".. away");
    Is(EdcItem(&L, Rd, NULL, 2, 6, 0, &th[1], 9), ED_W_PACK, ".. item");
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &th[0], 0, r, 16);
    CHECK(n == 2 && r[1].kind == EDP_TEXT && !strcmp(r[1].name, "This belongs to the pack in use"), ".. rows %d", n);
    Is(EdpStep(&L, Rd, NULL, 2, 6, 0, &th[0], 0, EDP_ID_AWAY, 0, 0), ED_W_PACK, ".. step");

    // the panel
    EdcReset(&L);
    EdcMap(&L, Rd, NULL);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), Add(2, 6, NTH_ITEM, 9, &slot);
    m = EdListNew(all.t, EdnRoom(&L, 2, 6, all.t, NTH_MAX), 2, 6, 0, ED_OK, th, 40);
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &th[0], 0, r, 16);
    CHECK(n == 5 && !strcmp(r[0].name, "New Sniffer Dog 1") && r[1].id == EDP_ID_KIND && r[2].id == EDP_ID_VISIT && r[3].id == EDP_ID_TURN && r[4].id == EDP_ID_AWAY, "rows %d", n);
    CHECK(!strcmp(r[1].name, "Kind") && !strcmp(Val(r, n, EDP_ID_KIND), "Sniffer Dog") && !strcmp(Val(r, n, EDP_ID_VISIT), "Both") && !strcmp(Val(r, n, EDP_ID_TURN), "0") &&
          !strcmp(r[4].name, "Take it away") && r[2].on, "values %s %s", r[1].value, r[2].value);
#define STEP(k, id, dir, big) Is(EdpStep(&L, Rd, NULL, 2, 6, 0, &th[k], 0, id, dir, big), 0, "panel step")
    STEP(0, EDP_ID_KIND, 1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).look == 1, "tough");
    STEP(0, EDP_ID_KIND, 1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).type == 11 && !Got(2, 6, NTH_ENEMY, 1).look, "a ghost after the dogs");  // v3.120.0 GHOST: six kinds more
    STEP(0, EDP_ID_KIND, -1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).type == 10 && Got(2, 6, NTH_ENEMY, 1).look == 1, "and back");
    STEP(0, EDP_ID_KIND, 0, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).type == 11, "Enter goes on");
    for (i = 0; i < 19; ++i) STEP(0, EDP_ID_KIND, 1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).type == 11 && !Got(2, 6, NTH_ENEMY, 1).look, "nineteen kinds: no Wheelchair in this room, no wall for a Wall Man");
    TestWallKind();
    TestGhosts(), TestNamed();
    EdcReset(&L);
    Add(2, 6, NTH_ENEMY, EDN_DEF_ENEMY, &slot), Add(2, 6, NTH_ITEM, 9, &slot);
    for (i = 0; i < 12; ++i) STEP(0, EDP_ID_KIND, 1, 0);  // round to the first (v3.121.0 NAMED: + 3; v3.122.0 ANYGHOST: + 1)
    STEP(0, EDP_ID_VISIT, 1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).visit == 1, "first");
    STEP(0, EDP_ID_VISIT, 0, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).visit == 2, "second");
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &th[0], 0, r, 16);
    CHECK(!strcmp(Val(r, n, EDP_ID_VISIT), "Second") && !strcmp(Val(r, n, EDP_ID_KIND), "Whitestool"), "%s", Val(r, n, EDP_ID_VISIT));
    STEP(0, EDP_ID_VISIT, 1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).visit == 0, "round");
    STEP(0, EDP_ID_VISIT, -1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).visit == 2, "backwards");
    STEP(0, EDP_ID_TURN, -1, 0);
    CHECK(Got(2, 6, NTH_ENEMY, 1).turn == 355, "5 left");
    STEP(0, EDP_ID_TURN, 1, 1);
    CHECK(Got(2, 6, NTH_ENEMY, 1).turn == 10, "15 right");
    n = L.nSteps;
    STEP(0, EDP_ID_TURN, 0, 0), STEP(0, EDP_ID_ITEM, 1, 0), STEP(0, EDP_ID_BACK, 0, 0), STEP(1, EDP_ID_KIND, 1, 0);
    CHECK(L.nSteps == n, "these do nothing");
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &th[1], 0, r, 16);
    CHECK(n == 5 && r[1].id == EDP_ID_ITEM && !strcmp(r[1].value, "Nutrition Drink"), "pickup rows %d", n);
    STEP(1, EDP_ID_ITEM, 1, 0);
    CHECK(Got(2, 6, NTH_ITEM, 1).item == 10, "next item");
    STEP(1, EDP_ID_ITEM, 1, 0), STEP(1, EDP_ID_ITEM, 1, 0);
    CHECK(Got(2, 6, NTH_ITEM, 1).item == 1, "round");
    STEP(1, EDP_ID_ITEM, -1, 0);
    CHECK(Got(2, 6, NTH_ITEM, 1).item == 11, "round back");
    for (i = 0; i < 9; ++i) STEP(1, EDP_ID_ITEM, 0, 0);
    CHECK(Got(2, 6, NTH_ITEM, 1).item == 11, "nine items");
    CHECK(!EdpRows(&L, Rd, NULL, 2, 6, 0, &th[1], 1, r, 16), "no page 2 for a pickup");
    m = EdListNew(all.t, EdnRoom(&L, 2, 6, all.t, NTH_MAX), 2, 6, 0, ED_OK, th, 40);
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &th[0], 1, r, 16);
    CHECK(n >= 5 && Row(r, n, EDP_ID_HEALTH) && HasRow(r, n, "These count for all of its kind"), "page 2 as for enemies");
    i = L.n;
    Is(EdpStep(&L, Rd, NULL, 2, 6, 0, &th[0], 1, EDP_ID_HEALTH, 1, 0), 0, "its health");
    CHECK(L.n > i, "the numbers of the kind changed");
    Taken("kind numbers and new things");
    STEP(0, EDP_ID_AWAY, 0, 0);
    CHECK(!EdnRead(&L, 2, 6, NTH_ENEMY, 1, &t), "taken away");
    n = EdpRows(&L, Rd, NULL, 2, 6, 0, &th[0], 0, r, 16);
    CHECK(n == 2 && !strcmp(r[1].name, "It is not there any more"), "rows of nothing");
    Is(EdpStep(&L, Rd, NULL, 2, 6, 0, &th[0], 0, EDP_ID_TURN, 1, 0), E(EDN_GONE), "step of nothing");
    EdcReset(&L);
    EdcMap(&L, Rd, NULL);
    for (room = 1; room < NTH_ROOMS && !NthEnemyRoomOk(7, room, 0); ++room) {}
    Is(Add(7, room, NTH_ENEMY, EDN_DEF_ENEMY, &slot), 0, "world 7");
    EdListNew(all.t, EdnRoom(&L, 7, room, all.t, NTH_MAX), 7, room, 0, ED_OK, th, 4);
    n = EdpRows(&L, Rd, NULL, 7, room, 0, th, 0, r, 16);
    CHECK(n == 4 && !Row(r, n, EDP_ID_VISIT), "no visit in world 7: %d", n);
    Is(EdpStep(&L, Rd, NULL, 7, room, 0, th, 0, EDP_ID_VISIT, 1, 0), 0, "nothing");
    CHECK(Got(7, room, NTH_ENEMY, 1).visit == 0, "still 0");
    Is(EdnVisit(&L, 7, room, NTH_ENEMY, 1, 1), E(EDN_BADVISIT), "no visits there");
    EdcReset(&L);
    EdcMap(&L, Rd, NULL);
}

// a change of a new thing, at random: most of them on a few rooms, so that they meet
static int NewChange(void)
{
    static const int kRoom[4][2] = { { 2, 6 }, { 2, 4 }, { 3, 1 }, { 7, 1 } };
    static const int kWhat[8] = { EDN_WHAT_OF(2, 0), EDN_WHAT_OF(3, 0), EDN_WHAT_OF(8, 1), EDN_WHAT_OF(10, 0), 9, 1, 11, 6 };
    const int r = (int)Rnd(4), stage = kRoom[r][0], room = kRoom[r][1], sort = (int)Rnd(2), slot = 1 + (int)Rnd(3);
    const int what = sort ? kWhat[4 + Rnd(4)] : kWhat[Rnd(4)];
    float at[3];
    at[0] = (float)((int)Rnd(5) - 2) * 100, at[1] = Rnd(3) ? 0.0f : -1250.0f, at[2] = (float)Rnd(5000);
    switch (Rnd(8)) {
    case 0: case 1: return EdnAdd(&L, stage, room, sort, what, at, (float)Rnd(1200) / 100 - 6, NULL, NULL, NULL);
    case 2: return Rnd(2) ? EdnAway(&L, stage, room, sort, slot) : EdnCancel(&L, stage, room, sort, slot);
    case 3: return EdnKind(&L, stage, room, sort, slot, what);
    case 4: return EdnVisit(&L, stage, room, sort, slot, (int)Rnd(3));
    case 5: return EdnPlace(&L, stage, room, sort, slot, at, (int)Rnd(2));
    case 6: return EdnTurn(&L, stage, room, sort, slot, (int)Rnd(720) - 360, (int)Rnd(2));
    default: return Rnd(4) ? EdnPlace(&L, stage, room, sort, slot, at, 1) : EdcRoomBack(&L, stage, room);
    }
}
// 10000 mixes of old and new changes, in runs short enough that no step falls out: undo to the start = the empty list
static void NewRandom(void)
{
    static Snap state[128];
    int run, it, at, top, most = 0;
    for (run = 0; run < 100; ++run) {
        int hot[6];
        for (it = 0; it < 6; ++it) hot[it] = (int)Rnd(g_nPool);
        EdcReset(&L);
        CHECK(EdcMap(&L, Rd, NULL), "map");
        state[0] = Take(), at = top = 0;
        for (it = 0; it < 100; ++it) {
            const int what = (int)Rnd(12);
            if (what == 0) at -= EdcUndo(&L);
            else if (what == 1) at += EdcAgain(&L);
            else {
                const int old = what < 5, before = L.nSteps, why = old ? Change(&g_pool[hot[Rnd(6)]], (int)Rnd(8), 0) : NewChange();
                const Snap s = Take();
                CHECK(why != EDC_READER && why != EDC_BROKEN, "run %d it %d: %d", run, it, why);
                if (why) CHECK(Same(s, state[at]), "run %d it %d: refused but changed", run, it);
                if (!Same(s, state[at])) {
                    if (L.at == at + 1) state[++at] = s, top = at;
                    else if (L.at == at && at) state[at] = s, top = at;   // (joined a drag)
                    else if (L.at == at - 1) --at, top = at;             // (a cancel, or a drag back to its beginning)
                    else CHECK(0, "run %d it %d: steps %d %d %d", run, it, before, L.at, at);
                } else if (L.at != at) at = L.at, top = L.nSteps;  // (a drag back to where it began)
                if (!why && L.nSteps < top) top = L.nSteps;
            }
            CHECK(L.at == at && Same(Take(), state[at]), "run %d it %d: not the model's state", run, it);
            if (L.n > most) most = L.n;
        }
        Taken("new and old");
        while (EdcAgain(&L)) {}
        while (EdcUndo(&L)) {}
        CHECK(!L.n && !EdcCount(&L, 0, 0), "run %d: undo to the start leaves %d", run, L.n);
    }
    CHECK(most > 60, "too little happened: %d", most);
    EdcReset(&L);
    EdcMap(&L, Rd, NULL);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    const char *path = argc > 1 ? argv[1] : "sh4.exe";
    unsigned start[PLC_STARTS];
    FILE *f;
    int i;
    if (!Load(path) || !(f = fopen(path, "rb"))) { printf("no stock exe\n"); return 1; }
    g_file = (unsigned char *)malloc(64u << 20);
    g_fileLen = (unsigned)fread(g_file, 1, 64u << 20, f);
    fclose(f);
    g_mark = PlcFnv(PLC_FNV0, g_file, g_fileLen);
    for (i = 0; i < PLC_STARTS; ++i) start[i] = U((i >= 13 ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4u * (i % 13));
    CHECK(PlcMapMake(&g_map, MEM, start, PLC_STARTS), "map");
    for (i = 0; i < ED_W_N; ++i) CHECK(!strcmp(kEdcWhy[i], kEdWhy[i]), "reason %d differs from the list's", i);
    for (i = 1; i < EDC_N; ++i) CHECK(Sentence(i), "reason %d has no sentence", i);
    EdcReset(&L);
    CHECK(EdcMap(&L, Rd, NULL), "the list's map");
    Every();
    printf("allowed: move %d turn %d away %d item %d lock %d open %d; both visits %d, this visit only %d\n",
           g_done[0], g_done[1], g_done[2], g_done[3], g_done[4], g_done[5], g_both, g_only);
    CHECK(g_done[0] > 500 && g_done[1] > 500 && g_done[2] > 300 && g_done[3] > 500 && g_done[4] > 80 && g_done[5] > 30 && g_both > 100 && g_only > 0, "too few");
    Numbers();
    Pool();
    Flat302(), Random();
    TakeIn();
    Drag();
    Full();
    Guard();
    Rules();
    New();
    NewRandom();
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
