// v3.110.0 EDITOR E2: native test of the editor's list of the things of a room (src\edlist_sim.h) against the stock exe.
// Reads the exe file (read only; argv[1], else SH4Decomp\orig\sh4.exe); no bytes of it are in this file, only counted numbers.
// build: test\build_edlist_test.cmd. "edlist_test.exe <exe> -v <stage> <room> <half>" prints one room's list.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/edlist_sim.h"

static int g_fail, g_checks;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
#define EQ(a, b) CHECK((a) == (b), "%s = %d, expected %d", #a, (int)(a), (int)(b))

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
static unsigned U(unsigned va)
{
    unsigned v = 0;
    Rd(NULL, va, &v, 4);
    return v;
}
static void Put(unsigned va, unsigned v) { memcpy(g_img + (va - BASE), &v, 4); }

static int g_used[ED_W_N];
static EdThing g_list[ED_ROOM_MAX];
static int List(int stage, int room, int half, int *err) { return EdListRoom(Rd, NULL, stage, room, half, g_list, ED_ROOM_MAX, err); }
static const EdThing *Find(int count, int kind, int n)
{
    int i;
    for (i = 0; i < count; ++i)
        if (g_list[i].kind == kind && g_list[i].n == n) return &g_list[i];
    return NULL;
}
static void Print(int count)
{
    int i, k;
    for (i = 0; i < count; ++i) {
        const EdThing *t = &g_list[i];
        printf("%-6s %3d %-36s flags %02X why", kEdGroupName[t->group], t->n, t->name, t->flags);
        for (k = 0; k < ED_CH_N; ++k) printf(" %d", t->why[k]);
        printf("\n");
    }
}

// ---- the stock exe: every room of every script once
static int g_hist[ED_CH_N][ED_W_N];
static void Stock(void)
{
    static PlcMap map;
    static unsigned char door[ED_STAGES][256];
    unsigned start[PLC_STARTS];
    int stage, half, room, i, k;
    int things = 0, rooms = 0, most = 0, enemies = 0, pickups = 0, plain = 0, rows = 0, shared = 0, two = 0, twoRow = 0, never = 0, one = 0;
    int places = 0, turns = 0, careful = 0, wall = 0, placed = 0, swapped = 0, keys = 0, checks = 0, named = 0, doorEntries = 0, groups[ED_GROUPS] = { 0 }, unplaced = 0;
    for (i = 0; i < PLC_STARTS; ++i) start[i] = U((i / 13 ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4u * (unsigned)(i % 13));
    CHECK(PlcMapMake(&map, g_img + (PLC_LO - BASE), start, PLC_STARTS), "the reader's map");
    for (half = 0; half < 2; ++half)
        for (stage = 0; stage < ED_STAGES; ++stage) {
            const int s = half * 13 + stage;
            int dup = 0;
            for (i = 0; i < s; ++i) dup |= start[i] == start[s];
            for (room = 0; room < 256; ++room) {
                int err, n = List(stage, room, half, &err), script = 0, spotSeen = 0;
                CHECK(n >= 0 && !err, "room %d:%d half %d: n %d err %d", stage, room, half, n, err);
                for (i = 0; i < n; ++i) {
                    const EdThing *t = &g_list[i];
                    CHECK(t->name[0] && strlen(t->name) < ED_NAME_MAX, "a name, %d:%d #%d", stage, room, i);
                    CHECK(t->group < ED_GROUPS && t->half == half, "group / half %d:%d #%d", stage, room, i);
                    for (k = 0; k < ED_CH_N; ++k) CHECK(t->why[k] < ED_W_N, "reason %d:%d #%d", stage, room, i);
                    if (t->kind != ED_K_DOOR) {
                        ++script;
                        CHECK(i == script - 1 && t->n == i, "object numbers in order %d:%d #%d is %d", stage, room, i, t->n);
                        if (dup) continue;
                        if (t->placeVa) ++places; if (t->placeVa) CHECK(PLK_OF(PlcField(&map, t->placeVa)) == PLK_PLACE && !memcmp(t->place, g_img + (t->placeVa - BASE), 12), "place word %08X", t->placeVa);
                        if (t->turnVa) ++turns; if (t->turnVa) CHECK(PLK_OF(PlcField(&map, t->turnVa)) == PLK_TURN && !memcmp(&t->turn, g_img + (t->turnVa - BASE), 4), "turn word %08X", t->turnVa);
                        if (t->thereVa) CHECK(U(t->thereVa) == 0x1Fu, "there word %08X", t->thereVa);
                        // what the editor offers, the reader of the saved pack must take (v3.111.0)
                        if (t->why[ED_CH_AWAY] == ED_OK) CHECK(PLK_OF(PlcField(&map, t->thereVa)) == PLK_THERE, "may go, and the reader says %u: %d:%d #%d", PLK_OF(PlcField(&map, t->thereVa)), stage, room, i);
                        if (t->why[ED_CH_AWAY] == ED_W_WAITS) CHECK(PLK_OF(PlcField(&map, t->thereVa)) == PLK_WAITS, "must stay, and the reader says %u: %d:%d #%d", PLK_OF(PlcField(&map, t->thereVa)), stage, room, i);
                        if (t->why[ED_CH_ITEM] == ED_OK) CHECK(PLK_OF(PlcField(&map, t->itemVa)) == PLK_ITEM, "item, and the reader says %u: %d:%d #%d", PLK_OF(PlcField(&map, t->itemVa)), stage, room, i);
                        if (t->itemVa) CHECK((U(t->itemVa) & 0xFF) == t->item, "item word %08X", t->itemVa);
                        CHECK((t->kind == ED_K_ENEMY) == (t->thereVa != 0), "a there word for every enemy and only them %d:%d #%d", stage, room, i);
                        enemies += t->kind == ED_K_ENEMY, pickups += t->kind == ED_K_PICKUP;
                        plain += t->kind == ED_K_PICKUP && t->flags & ED_F_PLAIN;
                        careful += !!(t->flags & ED_F_CAREFUL), wall += !!(t->flags & ED_F_WALL), placed += !!(t->flags & ED_F_PLACED);
                        named += !!strncmp(t->name, kEdGroupName[t->group], strlen(kEdGroupName[t->group]));
                        ++groups[t->group];
                        for (k = 0; k < ED_CH_N; ++k) ++g_hist[k][t->why[k]], g_used[t->why[k]] = 1;
                    } else {
                        for (k = 0; k < i; ++k) CHECK(g_list[k].kind != ED_K_DOOR || strcmp(g_list[k].name, t->name), "two doors of %d:%d are both \"%s\"", stage, room, t->name);
                        CHECK(t->group == ED_GROUP_DOOR && !t->placeVa && !t->turnVa && !t->thereVa && !t->itemVa, "a door has no words");
                        if (!(t->flags & ED_F_PLACED) && !half) ++unplaced;
                        // shared lines: counted once a room (the door tables are the same in both halves)
                        if (half) continue;
                        if (t->spot > spotSeen) spotSeen = t->spot, ++shared;
                        if (door[stage][t->n]) continue;
                        door[stage][t->n] = 1;
                        ++doorEntries;
                        rows += t->rows;
                        if (t->rooms[0] && t->rooms[1]) ++two, twoRow += t->rows > 0, never += !!(t->flags & ED_F_NEVER);
                        else ++one;
                        swapped += !!(t->flags & ED_F_SWAPPED), keys += !!(t->flags & ED_F_KEYDOOR), checks += !!(t->flags & ED_F_CHECK);
                        for (k = 0; k < t->rows && k < 2; ++k) CHECK(U(t->rowVa[k]) == t->n && U(t->rowVa[k] + 4) == t->rowType[k], "lock row of door %d", t->n);
                        for (k = 0; k < ED_CH_N; ++k) ++g_hist[k][t->why[k]], g_used[t->why[k]] = 1;
                    }
                }
                if (dup || !script) continue;
                things += script, ++rooms;
                if (script > most) most = script;
            }
        }
    printf("things %d in %d rooms, at most %d; enemies %d, pickups %d (%d plain), other %d, story %d\n", things, rooms, most, enemies, pickups, plain, groups[ED_GROUP_OTHER], groups[ED_GROUP_STORY]);
    printf("places %d (reader %d), turns %d (reader %d), placed %d, named %d; careful %d, wall %d\n", places, map.places, turns, map.turns, placed, named, careful, wall);
    printf("doors %d: two rooms %d (%d with a row, %d never), others %d; rows %d; shared places %d; swapped %d, key %d, check %d\n", doorEntries, two, twoRow, never, one, rows, shared, swapped, keys, checks);
    for (k = 0; k < ED_CH_N; ++k) {
        printf("change %d:", k);
        for (i = 0; i < ED_W_N; ++i)
            if (g_hist[k][i]) printf(" %d=%d", i, g_hist[k][i]);
        printf("\n");
    }
    // the plan's counts
    EQ(things, 3458); EQ(rooms, 356); EQ(most, 104); EQ(enemies, 782); EQ(pickups, 273); EQ(plain, 137);
    EQ(rows, 186); EQ(shared, 22); EQ(two, 278); EQ(twoRow, 122); EQ(never, 34);
    EQ(places, map.places); EQ(turns, map.turns);
    EQ(careful, 195); EQ(wall, 228); EQ(swapped, 50); EQ(keys, 23); EQ(checks, 83); EQ(doorEntries, 340);
    EQ(unplaced, 3);  // doors the pairs give a room that has no exit for them (2:9 twice, 2:24)
}
#define PIN_PICKUP_NONAME 22  // pickups with no item word in their script
#define PIN_ITEM_NUMBER 4     // pickups of an item items_table.inc has no name for
// every reason counted over all things and doors: a refusal rule taken out moves a number here
static const int kPinWhy[ED_CH_N][ED_W_N] = {
    [ED_CH_MOVE] = { [ED_OK] = 880, [ED_W_STORY] = 941, [ED_W_LATER] = 1223, [ED_W_NOPLACE] = 37, [ED_W_DOORSTILL] = 340, [ED_W_GHOST] = 79, [ED_W_SPECIAL] = 91, [ED_W_OWNSPOT] = 20, [ED_W_PUMOVE] = 116, [ED_W_SWORD] = 4, [ED_W_USED] = 67 },
    [ED_CH_TURN] = { [ED_OK] = 828, [ED_W_STORY] = 941, [ED_W_LATER] = 1223, [ED_W_NOTURN] = 89, [ED_W_DOORSTILL] = 340, [ED_W_GHOST] = 79, [ED_W_SPECIAL] = 91, [ED_W_OWNSPOT] = 20, [ED_W_PUMOVE] = 116, [ED_W_SWORD] = 4, [ED_W_USED] = 67 },
    [ED_CH_AWAY] = { [ED_OK] = 496, [ED_W_ONLYMONSTER] = 3016, [ED_W_GHOST] = 79, [ED_W_SPECIAL] = 91, [ED_W_WAITS] = 116 },
    [ED_CH_ITEM] = { [ED_OK] = 133, [ED_W_ONLYPICKUP] = 3525, [ED_W_OWNSPOT] = 136, [ED_W_SWORD] = 4 },
    [ED_CH_LOCK] = { [ED_OK] = 88, [ED_W_R302] = 4, [ED_W_ONLYDOOR] = 3458, [ED_W_NOROOM] = 62, [ED_W_NOLOCK] = 152, [ED_W_SHUT] = 34 },
    [ED_CH_OPEN] = { [ED_OK] = 38, [ED_W_R302] = 4, [ED_W_ONLYDOOR] = 3458, [ED_W_NOROOM] = 62, [ED_W_NOLOCK] = 152, [ED_W_NEVER] = 34, [ED_W_SWAPLOCK] = 50 },
};
static void Pins(void)
{
    int k, i;
    for (k = 0; k < ED_CH_N; ++k)
        for (i = 0; i < ED_W_N; ++i) CHECK(g_hist[k][i] == kPinWhy[k][i], "change %d reason %d: %d, expected %d", k, i, g_hist[k][i], kPinWhy[k][i]);
}
// v3.114.0 B1: Room 302: nine pickups a half may change (3 of the help, 6 of the pistol mode); all else stays, with its own reason
static void Flat302(void)
{
    int half, room, i, k;
    for (half = 0; half < 2; ++half) {
        int help = 0, pistol = 0, fridge = 0, doors = 0;
        for (room = 1; room <= 5; ++room) {
            const int n = List(1, room, half, NULL);
            CHECK(n > 0, "302 room %d half %d", room, half);
            for (i = 0; i < n; ++i) {
                const EdThing *t = &g_list[i];
                const int mine = t->flags & (ED_F_HELP | ED_F_PISTOL);
                help += !!(t->flags & ED_F_HELP), pistol += !!(t->flags & ED_F_PISTOL);
                CHECK(!(t->flags & ED_F_HELP) || room == 1, "help lies in the living room"); CHECK(!(t->flags & ED_F_PISTOL) || (room == 4 && t->item == 1), "bullets lie in the laundry room");
                for (k = 0; k < ED_CH_N; ++k)
                    CHECK((t->why[k] == ED_OK) == (mine && (k == ED_CH_MOVE || k == ED_CH_TURN || k == ED_CH_ITEM)), "302 half %d room %d #%d (%s): change %d gives %d", half, room, i, t->name, k, t->why[k]);
                if (t->kind == ED_K_PICKUP && t->item == 9 && !mine) { ++fridge; CHECK(t->why[ED_CH_MOVE] == ED_W_OWNSPOT && t->why[ED_CH_TURN] == ED_W_OWNSPOT, "a drink in the fridge: %d", t->why[ED_CH_MOVE]); }
                if (t->kind == ED_K_PICKUP && t->item == 0x10) CHECK(t->why[ED_CH_MOVE] == ED_W_PUMOVE, "the pistol");
                if (t->kind == ED_K_DOOR) { ++doors; CHECK(t->why[ED_CH_LOCK] == ED_W_R302 && t->why[ED_CH_OPEN] == ED_W_R302, "its doors"); }
            }
        }
        CHECK(help == 3 && pistol == 6 && fridge == 10 && doors == 8, "302 half %d: help %d pistol %d fridge %d doors %d", half, help, pistol, fridge, doors);
    }
    for (room = 1; room <= 11; ++room) {  // the way through a hole: nothing
        const int n = List(10, room, 0, NULL);
        for (i = 0; i < n; ++i)
            for (k = 0; k < ED_CH_N; ++k) CHECK(g_list[i].why[k] != ED_OK, "10:%d #%d", room, i);
    }
}
static void Texts(void)
{
    int i, j;
    for (i = 1; i < ED_W_N; ++i) {
        const char *s = kEdWhy[i];
        CHECK(s && s[0] && strlen(s) <= 60, "reason %d is empty or over 60: %s", i, s ? s : "?");
        CHECK(!strchr(s, '-'), "a dash in reason %d", i);
        for (j = 0; s[j]; ++j) CHECK(s[j] >= 32 && s[j] < 127, "not plain ASCII, reason %d", i);
        for (j = 1; j < i; ++j) CHECK(strcmp(s, kEdWhy[j]), "reasons %d and %d say the same", i, j);
        CHECK(g_used[i] || i == ED_W_PACK, "reason %d is used by no case of this test", i);  // (PACK: NewThings)
    }
}

// ---- which numbers of an enemy kind act (PLAN 2.2). H, S, D; '.' = not offered
static void Numbers(void)
{
    static const struct { int type, variant; const char *acts; int row; } k[] = {
        { 1, 0, "HS.", 1 }, { 2, 0, "H.D", 2 }, { 2, 1, "H.D", 2 }, { 3, 0, "HSD", 3 }, { 3, 3, "HSD", 3 }, { 4, 0, "...", -1 },
        { 5, 0, "H..", 5 }, { 5, 1, "H..", 6 }, { 5, 2, "..D", 7 }, { 6, 0, "HSD", 8 }, { 6, 1, "HSD", 9 }, { 7, 0, "H..", 10 },
        { 7, 1, "H..", 11 }, { 8, 1, "H..", 13 }, { 8, 2, "H..", 12 }, { 9, 0, "HSD", 14 }, { 9, 2, "HSD", 14 }, { 10, 0, "H.D", 15 },
        { 10, 1, "H.D", 16 }, { 11, 0, ".SD", 17 }, { 11, 3, ".SD", 20 }, { 12, 1, ".SD", 22 }, { 13, 1, ".SD", 24 }, { 14, 0, ".SD", 25 },
        { 15, 0, "..D", 26 }, { 15, 1, "...", -1 }, { 16, 0, "...", -1 }, { 17, 0, "...", -1 }, { 18, 0, "...", -1 }, { 0, 0, "...", -1 }, { 40, 0, "...", -1 } };
    int i, j, level;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        EdNumbers o;
        EdNumbersOf(k[i].type, k[i].variant, &o);
        for (j = 0; j < ED_NUMS; ++j) {
            CHECK((o.why[j] == ED_OK) == (k[i].acts[j] != '.'), "type %d/%d number %d: why %d", k[i].type, k[i].variant, j, o.why[j]);
            g_used[o.why[j]] = 1;
        }
        CHECK(o.rowVa == (k[i].row < 0 ? 0u : ED_STATS + 200u * (unsigned)k[i].row), "row of %d/%d: %08X", k[i].type, k[i].variant, o.rowVa);
        for (level = 0; level < 3 && o.rowVa; ++level) {  // Easy, Normal, Hard of the stock table: an offered number is there
            float f[10];
            CHECK(o.levelVa[level] == o.rowVa + 40u * (unsigned)(level + 1) && Rd(NULL, o.levelVa[level], f, 40), "level %d of %d/%d", level, k[i].type, k[i].variant);
            if (o.why[ED_NUM_HEALTH] == ED_OK) CHECK(f[0] >= 1 && f[0] <= 100000, "health of %d/%d: %f", k[i].type, k[i].variant, f[0]);
            if (o.why[ED_NUM_SPEED] == ED_OK) CHECK(f[3] > 0 || f[4] > 0, "speed of %d/%d", k[i].type, k[i].variant);
            if (o.why[ED_NUM_DAMAGE] == ED_OK) CHECK(f[5] > 0 || f[6] > 0 || f[7] > 0, "damage of %d/%d", k[i].type, k[i].variant);
        }
    }
    for (i = 0; i < ED_TYPES; ++i) CHECK(U(0x5B8BA0u + 4u * (unsigned)i) == kEdVariants[i], "variants of type %d", i);
}

static void Names(void)
{
    static const struct { int stage, room, half, kind, n; const char *name; unsigned key; } k[] = {
        { 1, 1, 0, ED_K_AUTO, 1, "Event 1", 1001001u }, { 1, 1, 0, ED_K_PLAYER, 0, "Start place 0", 1001000u },
        { 2, 8, 1, ED_K_ENEMY, 1, "Tough Sniffer Dog", 2008501u },  // a second half with a list of its own
        { 6, 3, 1, ED_K_ENEMY, 1, "Steve", 6003001u } };      // a list both halves share
    static const struct { int type, variant; const char *name; } e[] = {
        { 1, 0, "Flyer" }, { 4, 0, "Hanging figure" }, { 10, 0, "Sniffer Dog" }, { 10, 1, "Tough Sniffer Dog" }, { 2, 0, "Whitestool" },
        { 7, 1, "Thief Gum Head" }, { 8, 1, "Bottom (Twin Victim)" }, { 5, 2, "One Truth" }, { 11, 2, "Eric" }, { 13, 1, "Steve" }, { 16, 0, "Walter" } };
    int i, n, err, stage, room, half, door = 0, fallback = 0, shared = 0, enemyNoName = 0, pickupNoName = 0, itemNumber = 0;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const EdThing *t;
        n = List(k[i].stage, k[i].room, k[i].half, &err);
        t = Find(n, k[i].kind, k[i].n);
        CHECK(t && !strcmp(t->name, k[i].name) && t->key == k[i].key, "%d:%d #%d is \"%s\" key %u, not \"%s\"", k[i].stage, k[i].room, k[i].n,
              t ? t->name : "(none)", t ? t->key : 0u, k[i].name);
    }
    for (i = 0; i < (int)(sizeof e / sizeof e[0]); ++i)
        CHECK(!strcmp(EdEnemyName(e[i].type, e[i].variant), e[i].name), "enemy %d/%d", e[i].type, e[i].variant);
    CHECK(!strcmp(EdItemNameOf(0x0B), "Portable Medical Kit"), "item 11");
    for (stage = 0; stage < ED_STAGES; ++stage)
        for (room = 0; room < 256; ++room)
            for (half = 0; half < 2; ++half) {
                n = List(stage, room, half, &err);
                for (i = 0; i < n; ++i) {
                    const EdThing *t = &g_list[i];
                    if (t->kind == ED_K_ENEMY) enemyNoName += !strncmp(t->name, "Monster ", 8);
                    if (t->kind == ED_K_PICKUP) pickupNoName += !strncmp(t->name, "Pickup ", 7), itemNumber += !strncmp(t->name, "Item ", 5);
                    if (t->kind == ED_K_DOOR && !half && t->rooms[0] && t->rooms[1]) {
                        ++door;
                        fallback += !strncmp(t->name, "Door to room ", 13) && !EdRoomWords(stage, t->rooms[0] == room ? t->rooms[1] : t->rooms[0]);
                        shared += strchr(t->name, '(') != NULL && t->name[strlen(t->name) - 1] == ')';
                    }
                }
            }
    printf("names: %d door entries (%d without the other room's name, %d with brackets); no name: %d enemies, %d pickups; %d pickups by item number\n",
           door, fallback, shared, enemyNoName, pickupNoName, itemNumber);
    EQ(fallback, 0);
    EQ(enemyNoName, 0);
    EQ(pickupNoName, PIN_PICKUP_NONAME);
    EQ(itemNumber, PIN_ITEM_NUMBER);
    n = List(2, 4, 0, &err);
    CHECK(Find(n, ED_K_DOOR, 4) && !strcmp(Find(n, ED_K_DOOR, 4)->name, "Door to the passage by the toilets"), "door 4 of the ticket hall");
    CHECK(Find(n, ED_K_DOOR, 5) && !strcmp(Find(n, ED_K_DOOR, 5)->name, "Door to the stairs to the platforms"), "door 5");
    CHECK(Find(n, ED_K_DOOR, 6) && !strcmp(Find(n, ED_K_DOOR, 6)->name, "Door to the stairs to the platforms (2)"), "door 6 gets a number");
}

// ---- made-up rooms and tables (in this test's copy of the exe; put back afterwards)
static unsigned char *g_bak;
static void Back(void) { memcpy(g_img, g_bak, g_size); g_cut = 0xFFFFFFFFu; }
static unsigned g_at;
static void W(unsigned v) { Put(g_at, v), g_at += 4; }
static void C1(unsigned tag, unsigned a) { W(tag | 1u << 16), W(a); }
static void C3(unsigned tag, unsigned a, unsigned b, unsigned c) { W(tag | 3u << 16), W(a), W(b), W(c); }
#define MADE 0x00660000u
static void MadeUp(void)
{
    int err, n, i, j, k, door = 0;
    const EdThing *t;
    Back();
    g_at = MADE;
    C1(0, 5), C1(1, 3);                          // a first start of room 5 ..
    C1(0, 5);                                    // .. and the one that holds
    C1(1, 2), C1(7, 2), C3(8, 0, 0, 0), C1(11, 0);                            // 0: a Whitestool without the "there" word
    C1(1, 4), C1(15, 16), C3(8, 0, 0, 0);                                     // 1: a plain spot with a weapon
    C1(1, 4), C3(8, 0, 0, 0);                                                 // 2: a plain spot with no item word
    C1(1, 4), C1(15, 9), C1(2, 0x401000), C3(8, 0, 0, 0);                     // 3: a pickup with a function of its own
    C1(1, 99);                                                                // 4: a kind the list does not know
    C1(1, 2), C1(7, 2), C3(8, 0, 0, 0), C1(12, 0x1F), C1(11, 1);              // 5: an event start
    C1(1, 2), C1(7, 2), C3(8, 0, 0, 0), C1(12, 0x1F), C1(41, 7), C1(11, 0x20);  // 6: a shared number, on a wall
    C1(1, 2), C1(7, 2), C3(8, 0, 0, 0), C1(12, 0x1F), C1(38, 7);              // 7: a blocking flag
    C1(1, 3), C3(8, 0, 0, 0), C1(26, 2);                                      // 8: a model the story finds by its type
    C1(1, 3), C3(8, 0, 0, 0), C1(24, 0x618000);                               // 9: a model with an event of its own
    W(0xF0F0F0F0u);
    Put(ED_SCRIPTS_1 + 8, MADE);
    n = EdScript(Rd, NULL, 2, 5, 0, &(EdOut){ g_list, ED_ROOM_MAX, 0, 0 });
    CHECK(n == 1, "the made-up script reads");
    n = List(2, 5, 0, &err);
    for (i = 0; i < n && g_list[i].kind != ED_K_DOOR; ++i) {}
    EQ(i, 10);
    for (i = 0; i < n; ++i) {
        int k;
        for (k = 0; k < ED_CH_N; ++k) g_used[g_list[i].why[k]] = 1;
    }
    CHECK((t = Find(n, ED_K_ENEMY, 0)) && t->why[ED_CH_AWAY] == ED_W_NOSWITCH && t->why[ED_CH_MOVE] == ED_OK, "no there word");
    CHECK((t = Find(n, ED_K_PICKUP, 1)) && t->why[ED_CH_ITEM] == ED_W_PUKIND && t->why[ED_CH_MOVE] == ED_OK, "a weapon in a plain spot");
    CHECK((t = Find(n, ED_K_PICKUP, 2)) && t->why[ED_CH_ITEM] == ED_W_PUKIND && !strcmp(t->name, "Pickup 2"), "no item word");
    CHECK((t = Find(n, ED_K_PICKUP, 3)) && t->why[ED_CH_ITEM] == ED_W_OWNSPOT && t->why[ED_CH_MOVE] == ED_W_PUMOVE, "own function");
    CHECK(n > 4 && g_list[4].group == ED_GROUP_STORY && g_list[4].why[ED_CH_MOVE] == ED_W_STORY, "unknown kind");
    CHECK((t = Find(n, ED_K_ENEMY, 5)) && t->why[ED_CH_AWAY] == ED_W_WAITS && t->flags & ED_F_CAREFUL, "event start");
    CHECK((t = Find(n, ED_K_ENEMY, 6)) && t->why[ED_CH_AWAY] == ED_W_WAITS && t->flags & ED_F_WALL, "shared number, wall");
    CHECK((t = Find(n, ED_K_ENEMY, 7)) && t->why[ED_CH_AWAY] == ED_W_WAITS, "blocking flag");
    CHECK((t = Find(n, ED_K_MODEL, 8)) && t->why[ED_CH_MOVE] == ED_W_USED, "model with a type");
    CHECK((t = Find(n, ED_K_MODEL, 9)) && t->why[ED_CH_MOVE] == ED_W_USED, "model with an event");
    // a swapped door whose partner has no lock row: not even locked
    Back();
    n = List(2, 2, 0, &err);
    for (i = 0; i < n; ++i)
        if (g_list[i].kind == ED_K_DOOR && g_list[i].flags & ED_F_SWAPPED && g_list[i].nMates) { door = g_list[i].n; break; }
    CHECK(door, "a swapped door in 2:2");
    if (door) {
        const int mate = g_list[i].mate[0];
        unsigned at = U(ED_LOCKS + 8);
        CHECK(g_list[i].why[ED_CH_LOCK] == ED_OK && g_list[i].why[ED_CH_OPEN] == ED_W_SWAPLOCK, "swapped: lock only");
        for (; U(at) != 0xFFFFFFFFu; at += 32)
            if (U(at) == (unsigned)mate) Put(at, 250);
        n = List(2, 2, 0, &err);
        CHECK((t = Find(n, ED_K_DOOR, door)) && t->why[ED_CH_LOCK] == ED_W_SWAP && t->why[ED_CH_OPEN] == ED_W_SWAP, "partner without a row");
        g_used[ED_W_SWAP] = 1;
        // a line shared by eight doors, all with a lock row (not stock): more than the list of partners holds, so it is not locked by halves
        Back();
        for (k = 6; k <= 7; ++k) {
            EdExitHead h;
            unsigned p, q = MADE + 0x400, have = 0;
            CHECK(EdHead(Rd, NULL, 2, &h) && (p = U(h.head + 16 + 4)) != 0, "the exits of 2:2");
            for (j = 0; U(p + 4 + 56 * j + 12) % 256 != (unsigned)door; ++j) {}
            memcpy(g_img + (q + 4 - BASE), g_img + (p + 4 + 56 * j - BASE), 56);
            for (at = U(ED_LOCKS + 8); U(at) != 0xFFFFFFFFu && have < (unsigned)k; at += 32) {
                if (U(at) == (unsigned)door || U(at) > 255u) continue;
                for (j = 1; j <= (int)have && g_img[q + 4 + 56 * j + 12 - BASE] != U(at); ++j) {}
                if (j <= (int)have) continue;
                ++have;
                memcpy(g_img + (q + 4 + 56 * have - BASE), g_img + (q + 4 - BASE), 56), g_img[q + 4 + 56 * have + 12 - BASE] = (unsigned char)U(at);
            }
            Put(q, have + 1), Put(h.head + 16 + 4, q);
            n = List(2, 2, 0, &err);
            CHECK(have == (unsigned)k && !err && (t = Find(n, ED_K_DOOR, door)) && t->nMates == 6 && t->why[ED_CH_LOCK] == (k == 6 ? ED_OK : ED_W_SWAP), "%d partners: %d", k, t ? t->why[ED_CH_LOCK] : -1);
            Back();
        }
    }
    Back();
}

// ---- broken tables: an error or a shorter list, never a crash or a hang
static unsigned g_seed = 1234567u;
static unsigned Rnd(void) { return g_seed = g_seed * 1664525u + 1013904223u, g_seed >> 4; }
static void Broken(void)
{
    int err, n, i, good, round;
    unsigned tab, head, p, start;
    Back();
    good = List(2, 4, 0, &err);
    CHECK(good > 0 && !err, "2:4");
    start = U(ED_SCRIPTS_1 + 8);
    Put(ED_SCRIPTS_1 + 8, 0x12345678u);                     EQ(List(2, 4, 0, &err), ED_BROKEN);
    Back(); Put(ED_SCRIPTS_1 + 8, start + 2);               EQ(List(2, 4, 0, &err), ED_BROKEN);
    Back(); Put(ED_SCRIPTS_1 + 8, PLC_HI);                  EQ(List(2, 4, 0, &err), ED_BROKEN);
    Back(); for (p = start; p < PLC_HI; p += 4) Put(p, 0x00000002u);  EQ(List(2, 4, 0, &err), ED_BROKEN);  // no end
    Back(); Put(start, 0xFFFF0001u); for (p = start + 4; p < PLC_LO + 4 * (unsigned)PLC_WORDS; p += 4) if (U(p) == 0xF0F0F0F0u) Put(p, 0); EQ(List(2, 4, 0, &err), ED_BROKEN);
    Back(); g_cut = start + 64;                             EQ(List(2, 4, 0, &err), ED_BROKEN);
    // one room that never ends inside the block: the start of room 4, then nothing but objects up to the block's end
    Back(); g_at = PLC_HI - 4u * 600u; Put(ED_SCRIPTS_1 + 8, g_at); C1(0, 4); while (g_at + 8 <= PLC_HI) C1(1, 4);  EQ(List(2, 4, 0, &err), ED_BROKEN);
    // the door tables: the things of the room stay, err says so
    Back(); head = U(ED_EXITS + 8);
    for (i = 0; i < ED_ROOM_MAX && g_list[i].kind != ED_K_DOOR; ++i) {}
    Back(); Put(ED_EXITS + 8, 0x7FFFFFF0u);  n = List(2, 4, 0, &err); CHECK(n > 0 && n < good && err == 1, "wild head: %d err %d", n, err);
    Back(); Put(head, 100000u);              n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "too many rooms: %d err %d", n, err);
    Back(); Put(head + 4, 100000u);          n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "too many doors: err %d", err);
    Back(); Put(head + 8, 0xFFFFFFF0u);      n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "wild pairs: err %d", err);
    Back(); Put(head + 12, 4u);              n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "wild checks: err %d", err);
    Back(); Put(head + 16 + 4 * 3, 0x10u);   n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "wild exits: err %d", err);
    Back(); p = U(head + 16 + 4 * 3); Put(p, 0xFFu);  n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "255 exits: err %d", err);
    Back(); Put(ED_LOCKS + 8, 0x20u);        n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "wild locks: err %d", err);
    Back(); tab = U(ED_LOCKS + 8); for (i = 0; i < ED_LOCK_MAX + 8; ++i) Put(tab + 32u * (unsigned)i, 1);  n = List(2, 4, 0, &err); CHECK(n > 0 && err == 1, "locks without an end: err %d", err);
    // too small a list
    Back();
    {
        static EdThing small[4];
        memset(small, 0x5A, sizeof small);
        n = EdListRoom(Rd, NULL, 2, 4, 0, small, 3, &err);
        CHECK(n == 3 && err == 2 && small[3].group == 0x5A, "three of them: %d err %d", n, err);
    }
    EQ(List(99, 1, 0, &err), 0);
    EQ(List(2, 999, 0, &err), 0);
    EQ(List(2, 200, 0, &err), 0);
    // random damage
    for (round = 0; round < 3000; ++round) {
        int stage = 1 + (int)(Rnd() % 8u), room = 1 + (int)(Rnd() % 40u), half = (int)(Rnd() & 1u);
        unsigned script = U((half ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4u * (unsigned)stage), h = U(ED_EXITS + 4u * (unsigned)stage), lk = U(ED_LOCKS + 4u * (unsigned)stage);
        unsigned touched[24], old[24];
        for (i = 0; i < 24; ++i) {
            const unsigned what = Rnd() % 3u;
            unsigned at = what == 0 ? script + 4u * (Rnd() % 4000u) : what == 1 ? h + 4u * (Rnd() % 200u) : (lk ? lk : h) + 4u * (Rnd() % 100u);
            unsigned v = Rnd() % 3u == 0 ? Rnd() : Rnd() % 3u == 0 ? 0xFFFFFFFFu : (Rnd() % 40u) | (Rnd() % 4u) << 16;
            if (at < BASE || at - BASE + 4 > g_size) at = script;
            touched[i] = at, old[i] = U(at), Put(at, v);
        }
        n = List(stage, room, half, &err);
        CHECK(n >= ED_BROKEN && n <= ED_ROOM_MAX, "round %d: %d", round, n);
        for (i = 0; i < n; ++i) CHECK(memchr(g_list[i].name, 0, ED_NAME_MAX) != NULL, "round %d: a name without end", round);
        for (i = 23; i >= 0; --i) Put(touched[i], old[i]);
    }
    CHECK(!memcmp(g_img, g_bak, g_size), "the copy is as it was");
}

// ---------------------------------------------------------------- v3.113.0: new enemies and pickups
static unsigned g_bits;
static int NewBit(void *ctx, int sort, int world, int room, int slot)
{
    (void)ctx;
    return sort == NTH_ENEMY && world == 2 && room == 6 && (g_bits >> slot & 1u);
}
static NthThing Thing(int sort, int world, int room, int slot, int what)
{
    NthThing t;
    memset(&t, 0, sizeof t);
    t.sort = (unsigned char)sort, t.world = (unsigned char)world, t.room = (unsigned char)room, t.slot = (unsigned char)slot;
    EdnSet(&t, EDN_WHAT, (unsigned)what);
    return t;
}
static void Line(const EdAddLine *a, int enemy, int pickup, const char *what)
{
    CHECK(!strcmp(a[0].name, "New enemy") && !strcmp(a[1].name, "New pickup") && a[0].sort == NTH_ENEMY && a[1].sort == NTH_ITEM, "%s: names", what);
    CHECK(a[0].on == !enemy && !strcmp(a[0].why, kEdnWhy[enemy]), "%s: enemy %d \"%s\"", what, a[0].on, a[0].why);
    CHECK(a[1].on == !pickup && !strcmp(a[1].why, kEdnWhy[pickup]), "%s: pickup %d \"%s\"", what, a[1].on, a[1].why);
}
static void NewThings(void)
{
    static NthThing h[NTH_MAX];
    EdThing out[24];
    EdAddLine a[ED_ADDS];
    int i, n, closed = 0, w = 0, r;
    for (i = 1; i < EDN_W_N; ++i) CHECK(strlen(kEdnWhy[i]) > 10 && strlen(kEdnWhy[i]) < 56, "sentence %d", i);
    CHECK(!strcmp(kEdWhy[ED_W_PACK], "This belongs to the pack in use"), "the pack's sentence");
    EdListAdds(2, 6, NULL, 0, NULL, NULL, a), Line(a, 0, 0, "2:6");
    EdListAdds(1, 3, NULL, 0, NULL, NULL, a), Line(a, EDN_302, EDN_302, "302");
    EdListAdds(10, 3, NULL, 0, NULL, NULL, a), Line(a, EDN_302, EDN_302, "302 again");
    EdListAdds(9, 3, NULL, 0, NULL, NULL, a), Line(a, EDN_WORLD, EDN_WORLD, "world 9");
    EdListAdds(12, 3, NULL, 0, NULL, NULL, a), Line(a, EDN_WORLD, EDN_WORLD, "world 12");
    EdListAdds(2, 49, NULL, 0, NULL, NULL, a), Line(a, EDN_ROOM, EDN_ROOM, "no such room");
    EdListAdds(2, 200, NULL, 0, NULL, NULL, a), Line(a, EDN_ROOM, EDN_ROOM, "room 200");
    for (r = 1; r < NTH_ROOMS && !closed; ++r)
        for (w = 2; w <= 8 && !closed; ++w)
            if (NthRoomOk(w, r, 0) && !NthEnemyRoomOk(w, r, 0)) closed = r * 100 + w;
    CHECK(closed, "a closed room");
    EdListAdds(closed % 100, closed / 100, NULL, 0, NULL, NULL, a), Line(a, EDN_CLOSED, 0, "closed");
    for (i = 0; i < 8; ++i) h[i] = Thing(NTH_ENEMY, 2, 6, i + 1, EDN_DEF_ENEMY);
    EdListAdds(2, 6, h, 7, NULL, NULL, a), Line(a, 0, 0, "seven");
    EdListAdds(2, 6, h, 8, NULL, NULL, a), Line(a, EDN_FULL8E, 0, "eight");
    EdListAdds(2, 4, h, 8, NULL, NULL, a), Line(a, 0, 0, "eight elsewhere");
    for (i = 0; i < 8; ++i) h[i].sort = NTH_ITEM, h[i].item = 9;
    EdListAdds(2, 6, h, 8, NULL, NULL, a), Line(a, 0, EDN_FULL8I, "eight pickups");
    for (i = 0; i < NTH_MAX; ++i) h[i] = Thing(NTH_ITEM, 3, 1 + i / 8, 1 + i % 8, 9);
    EdListAdds(2, 6, h, NTH_MAX - 1, NULL, NULL, a), Line(a, 0, 0, "255");
    EdListAdds(2, 6, h, NTH_MAX, NULL, NULL, a), Line(a, EDN_FULL, EDN_FULL, "256");
    g_bits = 0x1FEu;
    EdListAdds(2, 6, NULL, 0, NewBit, NULL, a), Line(a, EDN_SPENT, 0, "spent");
    g_bits = 0x0FEu;
    EdListAdds(2, 6, NULL, 0, NewBit, NULL, a), Line(a, 0, 0, "one left");
    g_bits = 0;

    h[0] = Thing(NTH_ENEMY, 2, 6, 1, EDN_DEF_ENEMY), h[0].x = 100, h[0].y = -1250, h[0].z = 3480, h[0].turn = 270;
    h[1] = Thing(NTH_ENEMY, 2, 6, 3, EDN_WHAT_OF(10, 1)), h[1].visit = 2, h[1].turn = 180;
    h[2] = Thing(NTH_ENEMY, 2, 6, 4, EDN_DEF_ENEMY), h[2].visit = 1;
    h[3] = Thing(NTH_ENEMY, 2, 7, 1, EDN_DEF_ENEMY);
    h[4] = Thing(NTH_ENEMY, 3, 6, 1, EDN_DEF_ENEMY);
    h[5] = Thing(NTH_ITEM, 2, 6, 1, 9);
    h[6] = Thing(NTH_ITEM, 2, 6, 2, 1);
    h[7] = Thing(NTH_ITEM, 2, 6, 5, 9);
    n = EdListNew(h, 8, 2, 6, 0, ED_OK, out, 24);
    CHECK(n == 6, "entries %d", n);
    CHECK(!strcmp(out[0].name, "New Sniffer Dog 1") && !strcmp(out[1].name, "New Tough Sniffer Dog 1") && !strcmp(out[2].name, "New Sniffer Dog 2"), "%s / %s / %s", out[0].name, out[1].name, out[2].name);
    CHECK(!strcmp(out[3].name, "New Nutrition Drink 1") && !strcmp(out[4].name, "New Pistol Bullets 1") && !strcmp(out[5].name, "New Nutrition Drink 2"), "%s / %s / %s", out[3].name, out[4].name, out[5].name);
    CHECK(out[0].kind == ED_K_ENEMY && out[0].group == ED_GROUP_ENEMY && out[0].type == 10 && !out[0].variant && out[1].variant == 1 && !out[0].half, "enemy fields");
    CHECK(out[3].kind == ED_K_PICKUP && out[3].group == ED_GROUP_PICKUP && out[3].item == 9 && !out[3].type, "pickup fields");
    CHECK(out[0].place[0] == 100 && out[0].place[1] == -1250 && out[0].place[2] == 3480 && !out[0].placeVa && !out[0].turnVa && !out[0].thereVa && !out[3].itemVa, "no words of the game");
    CHECK(out[0].turn < -1.57f && out[0].turn > -1.572f && out[1].turn > 3.14f && out[1].turn < 3.142f, "turn %f %f", out[0].turn, out[1].turn);
    CHECK(out[0].flags == (ED_F_NEW | ED_F_PLACED) && out[3].flags == (ED_F_NEW | ED_F_PLACED | ED_F_PLAIN), "flags %X %X", out[0].flags, out[3].flags);
    CHECK((out[1].flags & ED_F_NOTNOW) && !(out[2].flags & ED_F_NOTNOW), "first visit");
    CHECK(!out[0].why[ED_CH_MOVE] && !out[0].why[ED_CH_TURN] && !out[0].why[ED_CH_AWAY] && out[0].why[ED_CH_ITEM] == ED_W_ONLYPICKUP && out[0].why[ED_CH_LOCK] == ED_W_ONLYDOOR && out[0].why[ED_CH_OPEN] == ED_W_ONLYDOOR, "may");
    CHECK(!out[3].why[ED_CH_MOVE] && !out[3].why[ED_CH_AWAY] && !out[3].why[ED_CH_ITEM], "a pickup may");
    for (i = 0; i < n; ++i) {
        int k;
        CHECK(out[i].n >= 0x8000, "number above the game's: %d", out[i].n);
        CHECK(EdnSortOf(&out[i]) == (i < 3 ? NTH_ENEMY : NTH_ITEM), "sort %d", i);
        for (k = 0; k < i; ++k) CHECK(out[k].n != out[i].n, "one number twice");
    }
    CHECK(EdnSlotOf(&out[2]) == 4 && EdnSlotOf(&out[5]) == 5, "slots");
    n = EdListNew(h, 8, 2, 6, 1, ED_W_PACK, out, 24);
    CHECK(n == 6 && !(out[1].flags & ED_F_NOTNOW) && (out[2].flags & ED_F_NOTNOW) && out[0].half == 1, "second visit");
    CHECK(out[0].why[ED_CH_MOVE] == ED_W_PACK && out[0].why[ED_CH_TURN] == ED_W_PACK && out[0].why[ED_CH_AWAY] == ED_W_PACK && out[3].why[ED_CH_ITEM] == ED_W_PACK, "of another pack");
    CHECK(EdListNew(h, 8, 2, 6, 0, ED_OK, out, 2) == 2 && !EdListNew(h, 8, 2, 8, 0, ED_OK, out, 24), "cap and empty room");
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "sh4.exe";
    if (!Load(path)) return printf("cannot read %s\n", path), 2;
    g_bak = (unsigned char *)malloc(g_size);
    memcpy(g_bak, g_img, g_size);
    if (argc > 5 && !strcmp(argv[2], "-v")) {
        int err, n = List(atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), &err);
        Print(n);
        return printf("%d entries, err %d\n", n, err), 0;
    }
    Stock();
    Pins(), Flat302();
    Numbers();
    Names();
    MadeUp();
    Broken();
    Texts();
    NewThings();
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
