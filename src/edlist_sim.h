// v3.110.0 EDITOR E2: the list of the things of a room, for the in-game editor (test\edlist_test.c; staging\editor\PLAN.md)
// Pure rules: no Windows calls, no globals of the mod. The caller gives a "read memory" function, so the dll reads the
// running game and the test reads the exe file. Everything read is checked: a broken table gives an error, never a crash.
// Sources in the game: the room scripts (0x52C4C0 / 0x52C530 / 0x52CA00: a word tag | count << 16, then the arguments;
// F0F0F0F0 ends a stage), the exit tables (0x62FFFC) and lock tables (0x634188, DoorLockCheck 0x4FDE90), the enemy stat
// table (0x5B8D80, 0x468DC0).
#ifndef EDLIST_SIM_H
#define EDLIST_SIM_H
#include <stdio.h>
#include <string.h>
#include "places_sim.h"          // PLC_LO, PLC_HI, PLC_WORDS: where the room scripts lie
#include "ednames_table.inc"     // tools\gen_ednames.py
#include "ednew_sim.h"           // v3.113.0 new enemies and pickups

typedef int (*EdRead)(void *ctx, unsigned va, void *out, unsigned n);  // 1 = all n bytes read, 0 = not readable

#define ED_SCRIPTS_1   0x006553A4u   // unsigned[13]: each stage's script
#define ED_SCRIPTS_2   0x006553D8u   // .. of the second half of the game
#define ED_EXITS       0x0062FFFCu   // exit table head per stage
#define ED_LOCKS       0x00634188u   // lock table per stage
#define ED_STATS       0x005B8D80u   // enemy numbers: 200 bytes a row
#define ED_TYPE_TAB    0x00615348u   // enemy type rows (command 6 names one directly), 16 bytes
#define ED_STAGES      13
#define ED_ROOM_MAX    192           // entries of one room (stock: 104 things in one, and some doors)
#define ED_LOCK_MAX    256           // rows of a lock table before it counts as broken
#define ED_MATE_MAX    6
#define ED_NAME_MAX    64
#define ED_BROKEN      (-1)

enum { ED_GROUP_ENEMY, ED_GROUP_PICKUP, ED_GROUP_DOOR, ED_GROUP_OTHER, ED_GROUP_STORY, ED_GROUPS };
static const char *const kEdGroupName[ED_GROUPS] = { "Enemy", "Pickup", "Door", "Other", "Story" };
// EdThing.kind: the scripts' own kinds, and the doors
enum { ED_K_PLAYER = 1, ED_K_ENEMY, ED_K_MODEL, ED_K_PICKUP, ED_K_LOOK, ED_K_TASK, ED_K_EXAMINE, ED_K_MEMO, ED_K_AUTO,
       ED_K_EVTASK, ED_K_CAMZONE, ED_K_DOOR };
// the kinds of change
enum { ED_CH_MOVE, ED_CH_TURN, ED_CH_AWAY, ED_CH_ITEM, ED_CH_LOCK, ED_CH_OPEN, ED_CH_N };
// EdThing.flags
#define ED_F_CAREFUL   0x0001u  // enemy with a story flag, a shared number or an event start: turn and small moves only
#define ED_F_WALL      0x0002u  // enemy on a wall or ceiling: only along its own height
#define ED_F_PLAIN     0x0004u  // pickup without a story of its own
#define ED_F_KEYDOOR   0x0008u  // door with a key: opening it leaves the key and the story flag
#define ED_F_CHECK     0x0010u  // door with a check of its own: it may stay shut although "always open"
#define ED_F_NEVER     0x0020u  // door the game never opens
#define ED_F_SWAPPED   0x0040u  // door that shares its line with another one (the story swaps them)
#define ED_F_PLACED    0x0080u  // place[] is known
#define ED_F_NEW       0x0100u  // v3.113.0: a new thing of a pack (EdListNew), n = EDN_ENTRY_N
#define ED_F_NOTNOW    0x0200u  // .. that is not there on the visit being edited
#define ED_F_HELP      0x0400u  // v3.114.0 B1: Room 302's three pickups that the game puts out only as help after failed tries (0x4F7850)
#define ED_F_PISTOL    0x0800u  // .. and its bullets of One Weapon Mode with the pistol (0x4F78A0: mode 2)

// ---------------------------------------------------------------- why not
enum { ED_OK, ED_W_R302, ED_W_STORY, ED_W_LATER, ED_W_NOPLACE, ED_W_NOTURN, ED_W_DOORSTILL, ED_W_ONLYMONSTER, ED_W_ONLYPICKUP,
       ED_W_ONLYDOOR, ED_W_GHOST, ED_W_SPECIAL, ED_W_WAITS, ED_W_NOSWITCH, ED_W_OWNSPOT, ED_W_PUMOVE, ED_W_SWORD, ED_W_PUKIND,
       ED_W_NOROOM, ED_W_NOLOCK, ED_W_NEVER, ED_W_SHUT, ED_W_SWAPLOCK, ED_W_SWAP, ED_W_USED,
       ED_W_NUMSTORY, ED_W_NUMSPEED, ED_W_NUMATTACK, ED_W_NUMNONE, ED_W_NUMWALTER, ED_W_PACK, ED_W_N };
static const char *const kEdWhy[ED_W_N] = {
    "",
    "The doors of Room 302 stay as they are",               // ED_W_R302 (v3.114.0 B1)
    "This belongs to the story, so it stays",               // ED_W_STORY
    "Notes and spots to look at come later",                // ED_W_LATER
    "This thing has no place of its own",                   // ED_W_NOPLACE
    "This thing has no direction of its own",               // ED_W_NOTURN
    "A door cannot be moved or turned",                     // ED_W_DOORSTILL
    "Only a monster can be taken away",                     // ED_W_ONLYMONSTER
    "Only a pickup holds an item",                          // ED_W_ONLYPICKUP
    "Only a door can be locked or opened",                  // ED_W_ONLYDOOR
    "Ghosts and Walter stay as the game has them",          // ED_W_GHOST
    "Only ordinary monsters can be changed so far",         // ED_W_SPECIAL
    "The story may wait for this one to die",               // ED_W_WAITS
    "This one has no switch for being there",               // ED_W_NOSWITCH
    "This spot has a story of its own, so it stays",        // ED_W_OWNSPOT
    "Weapons and story items stay where they are",          // ED_W_PUMOVE
    "Some need the Sword of Obedience, so it stays",        // ED_W_SWORD
    "Only healing items, ammo and charms can change",       // ED_W_PUKIND
    "There is no room behind this door",                    // ED_W_NOROOM
    "This door has no lock to change yet",                  // ED_W_NOLOCK
    "The game never lets this door open",                   // ED_W_NEVER
    "This door is locked for good already",                 // ED_W_SHUT
    "The story swaps this door, it can only be locked",     // ED_W_SWAPLOCK
    "The story swaps this door, so it stays",               // ED_W_SWAP
    "The story uses this thing, so it stays",               // ED_W_USED
    "Story fights keep their health for now",               // ED_W_NUMSTORY
    "Changing speed does nothing for this monster",         // ED_W_NUMSPEED
    "Its damage is set by each attack, not here",           // ED_W_NUMATTACK
    "This one has no numbers to change",                    // ED_W_NUMNONE
    "Walter keeps his own health for now",                  // ED_W_NUMWALTER
    "This belongs to the pack in use",                      // ED_W_PACK
};

typedef struct {
    unsigned char group, kind, half;
    unsigned short n;                          // object number in the room's script (0 = first), or the door's number
    unsigned short flags;                      // ED_F_*
    unsigned placeVa, turnVa, thereVa, itemVa; // the words of the script, 0 = none
    float place[3], turn;                      // a door: a point before it (ED_F_PLACED), turn 0
    unsigned char why[ED_CH_N];                // ED_OK = may be changed, else ED_W_*
    unsigned char type, variant;               // enemy
    unsigned char item;                        // pickup: the item number, 0 = none named
    unsigned char rooms[2];                    // door: the rooms on its two sides, 0 = none
    unsigned char rows, rowType[2];            // door: its lock rows (all of them must pass)
    unsigned rowVa[2];
    unsigned char nMates, mate[ED_MATE_MAX];   // door: the doors it shares a line with
    unsigned char spot;                        // door: 0, or the number of that shared line in this room
    unsigned key;                              // script thing: the key a names file would give its own name by
    char name[ED_NAME_MAX];
} EdThing;

static int EdU32(EdRead rd, void *ctx, unsigned va, unsigned *v) { return rd(ctx, va, v, 4); }

// ---------------------------------------------------------------- enemy kinds and their numbers
#define ED_TYPES 19
static const unsigned char kEdVariants[ED_TYPES] = { 1, 1, 1, 1, 1, 3, 2, 2, 2, 1, 2, 4, 2, 2, 1, 2, 2, 1, 1 };  // 0x5B8BA0
// the eight ordinary kinds: the ones that may be moved and taken away
static int EdOrdinary(int type, int variant)
{
    if (type == 5 && variant == 2) return 0;  // the One Truth
    return type == 2 || type == 3 || (type >= 5 && type <= 10);
}
static int EdGhost(int type) { return type >= 11 && type <= 16; }  // the victims' and story ghosts, and Walter
static const char *EdEnemyName(int type, int variant)  // the randomizer pages' spellings
{
    static const char *const kVictim[4] = { "Jimmy", "Peter", "Eric", "Toby" };
    switch (type) {
    case 1: return "Flyer";
    case 2: return "Whitestool";
    case 3: return "Hummer";
    case 4: return "Hanging figure";
    case 5: return variant == 2 ? "One Truth" : "Wall Man";
    case 6: return "Wheelchair";
    case 7: return variant == 1 ? "Thief Gum Head" : "Gum Head";
    case 8: return variant == 1 ? "Bottom (Twin Victim)" : "Twin Victim";
    case 9: return "Tremer";
    case 10: return variant == 1 ? "Tough Sniffer Dog" : "Sniffer Dog";
    case 11: return variant >= 0 && variant < 4 ? kVictim[variant] : "Victim";
    case 12: return variant == 1 ? "Sharon" : "Cynthia";
    case 13: return variant == 1 ? "Steve" : "Jasper";
    case 14: return "Andrew";
    case 15: return "Richard";
    case 16: return "Walter";
    case 17: return "Patient";
    case 18: return "Helper";
    }
    return NULL;
}
enum { ED_NUM_HEALTH, ED_NUM_SPEED, ED_NUM_DAMAGE, ED_NUMS };
typedef struct {
    unsigned rowVa;               // the 200 byte row, 0 = the kind has none
    unsigned levelVa[3];          // Easy, Normal, Hard: health +0, speed +12 and +16, damage +20 +24 +28 (floats)
    unsigned char why[ED_NUMS];   // ED_OK = the number acts, else ED_W_*
} EdNumbers;
// the variant whose row the numbers go to: a variant past the type's rows asks for row 0 (the Hummer's code always does,
// the Tremer's other two are sizes of its one model)
static int EdStatVariant(int type, int variant)
{
    return type >= 0 && type < ED_TYPES && variant >= 0 && variant < kEdVariants[type] ? variant : 0;
}
static void EdNumbersOf(int type, int variant, EdNumbers *o)
{
    int v, row = 0, i, h = ED_W_NUMNONE, s = ED_W_NUMNONE, d = ED_W_NUMNONE;
    memset(o, 0, sizeof *o);
    v = EdStatVariant(type, variant);
    switch (type) {
    case 3: case 6: case 9: h = s = d = ED_OK; break;                                   // Hummer, Wheelchair, Tremer
    case 2: case 10: h = d = ED_OK, s = ED_W_NUMSPEED; break;                           // Whitestool, the dogs
    case 1: h = s = ED_OK, d = ED_W_NUMATTACK; break;                                   // the flyer
    case 5:
        if (v == 2) h = ED_W_NUMSTORY, s = ED_W_NUMSPEED, d = ED_OK;                    // the One Truth
        else h = ED_OK, s = ED_W_NUMSPEED, d = ED_W_NUMATTACK;
        break;
    case 7: case 8: h = ED_OK, s = ED_W_NUMSPEED, d = ED_W_NUMATTACK; break;            // Gum Head, Twin Victim
    case 11: case 12: case 13: case 14: h = ED_W_NUMSTORY, s = d = ED_OK; break;        // ghosts
    case 15:  // Richard: no code reads a speed for him; his second row is the Patient's and holds no damage
        h = ED_W_NUMSTORY, s = ED_W_NUMSPEED, d = v ? ED_W_NUMNONE : ED_OK;
        break;
    case 16: h = ED_W_NUMWALTER, s = ED_W_NUMSPEED, d = ED_W_NUMATTACK; break;
    }
    o->why[ED_NUM_HEALTH] = (unsigned char)h, o->why[ED_NUM_SPEED] = (unsigned char)s, o->why[ED_NUM_DAMAGE] = (unsigned char)d;
    if (h != ED_OK && s != ED_OK && d != ED_OK) return;  // (no row is offered)
    for (i = 0; i < type; ++i) row += kEdVariants[i];
    o->rowVa = ED_STATS + 200u * (unsigned)(row + v);
    for (i = 0; i < 3; ++i) o->levelVa[i] = o->rowVa + 40u * (unsigned)(i + 1);
}

// ---------------------------------------------------------------- names
static const char *EdItemNameOf(int id)
{
    unsigned i;
    for (i = 0; i < sizeof kEdItemNames / sizeof kEdItemNames[0]; ++i)
        if (kEdItemNames[i].id == id) return kEdItemNames[i].name;
    return NULL;
}
static const char *EdRoomWords(int stage, int room)
{
    unsigned i;
    for (i = 0; i < sizeof kEdRoomNames / sizeof kEdRoomNames[0]; ++i)
        if (kEdRoomNames[i].stage == stage && kEdRoomNames[i].room == room) return kEdRoomNames[i].to;
    return NULL;
}
static const char *EdObjectName(unsigned key)  // a name from the further names file (tools\gen_ednames.py), NULL = none
{
    unsigned i;
    for (i = 0; kEdObjNames[i].name; ++i)
        if (kEdObjNames[i].key == key) return kEdObjNames[i].name;
    return NULL;
}

// ---------------------------------------------------------------- one object of a room script
typedef struct {
    int kind, type, funcs, hasPlace, hasTurn, hasItem, hasThere, shared, story, record, tasktype;
    unsigned place[3], turn, mode, there, item, takenBit;
    unsigned placeVa, turnVa, thereVa, itemVa;
} EdObj;
// va = the address of the first argument, a = the arguments, c = how many were read
static void EdCommand(EdObj *o, int tag, unsigned va, const unsigned *a, int c)
{
    if (c < 1) return;
    switch (tag) {
    case 1: o->kind = (int)a[0]; break;
    case 2: case 3: case 4: case 5: o->funcs = 1; break;
    case 6: if (a[0] >= ED_TYPE_TAB && a[0] < ED_TYPE_TAB + 16u * 0x17u && !((a[0] - ED_TYPE_TAB) % 16u)) o->type = (int)((a[0] - ED_TYPE_TAB) / 16u); break;
    case 7: o->type = a[0] < 0x100u ? (int)a[0] : 0; break;
    case 8:
        if (c < 3) break;
        o->hasPlace = 1, o->placeVa = va;
        memcpy(o->place, a, 12);
        break;
    case 9: o->hasTurn = 1, o->turnVa = va, o->turn = a[0]; break;
    case 10:
        o->mode = a[0];
        if (c >= 2) o->hasThere = 1, o->thereVa = va + 4u, o->there = a[1];
        if (c >= 3 && a[2]) o->shared = 1;
        break;
    case 11: case 13: case 36: o->mode = a[0]; break;
    case 12: case 14: o->hasThere = 1, o->thereVa = va, o->there = a[0]; break;
    case 15: o->hasItem = 1, o->itemVa = va, o->item = a[0]; break;
    case 27: o->takenBit = a[0]; break;  // v3.114.0 B1
    case 41: o->shared = 1; break;
    case 25: case 38: o->story = 1; break;
    case 24: case 32: o->record = a[0] != 0; break;
    case 26: o->tasktype = (a[0] & 0xFFFFu) != 0; break;
    }
}
// ---------------------------------------------------------------- what may be changed
static void EdMoveTurn(EdThing *t, int why)
{
    t->why[ED_CH_MOVE] = (unsigned char)(why ? why : t->placeVa ? ED_OK : ED_W_NOPLACE);
    t->why[ED_CH_TURN] = (unsigned char)(why ? why : t->turnVa ? ED_OK : ED_W_NOTURN);
}
static void EdJudge(EdThing *t, const EdObj *o, int stage)
{
    int why;
    t->why[ED_CH_AWAY] = ED_W_ONLYMONSTER, t->why[ED_CH_ITEM] = ED_W_ONLYPICKUP;
    t->why[ED_CH_LOCK] = t->why[ED_CH_OPEN] = ED_W_ONLYDOOR;
    switch (t->kind) {
    case ED_K_ENEMY: {
        const int waits = o->story || o->shared || (o->mode & 0xFu);
        t->group = ED_GROUP_ENEMY;
        if (waits) t->flags |= ED_F_CAREFUL;
        if ((o->mode & 0xF0u) > 0x10u) t->flags |= ED_F_WALL;
        why = EdGhost(t->type) ? ED_W_GHOST : !EdOrdinary(t->type, t->variant) ? ED_W_SPECIAL : ED_OK;
        EdMoveTurn(t, why);
        t->why[ED_CH_AWAY] = (unsigned char)(why ? why : waits ? ED_W_WAITS : !t->thereVa || o->there != 0x1Fu ? ED_W_NOSWITCH : ED_OK);
        break;
    }
    case ED_K_PICKUP:
        t->group = ED_GROUP_PICKUP;
        if (!o->record && !o->funcs) t->flags |= ED_F_PLAIN;
        if (t->item == 5) why = ED_W_SWORD;
        else why = t->flags & ED_F_PLAIN ? ED_OK : ED_W_PUMOVE;
        EdMoveTurn(t, why);
        t->why[ED_CH_ITEM] = (unsigned char)(t->item == 5 ? ED_W_SWORD : !(t->flags & ED_F_PLAIN) ? ED_W_OWNSPOT :
                                             !t->itemVa || !(o->item >= 1u && o->item <= 11u && o->item != 6u && o->item != 7u) ? ED_W_PUKIND : ED_OK);
        if (stage == 1 && (t->flags & ED_F_PLAIN)) {  // v3.114.0 B1: Room 302 has no other plain pickup (test\edlist_test.c counts them)
            t->flags |= o->takenBit >= 0x27u && o->takenBit <= 0x29u ? ED_F_HELP : ED_F_PISTOL;
        } else if (stage == 1 && t->item >= 1 && t->item <= 11) EdMoveTurn(t, ED_W_OWNSPOT);  // (the drinks in the fridge)
        break;
    case ED_K_MODEL:
        t->group = ED_GROUP_OTHER;
        EdMoveTurn(t, o->story || o->record || o->tasktype ? ED_W_USED : ED_OK);
        break;
    case ED_K_LOOK: case ED_K_EXAMINE: case ED_K_MEMO:
        t->group = ED_GROUP_OTHER;
        EdMoveTurn(t, ED_W_LATER);
        break;
    default:  // player starts, tasks, room events, event tasks, camera zones, and a kind this list does not know
        t->group = ED_GROUP_STORY;
        EdMoveTurn(t, ED_W_STORY);
        break;
    }
}
// v3.114.0 C1: the names made with a number or a room: whole sentences, so a translator may turn them round (tools\gen_words_keys.py reads these)
static const char *const kEdNumName[ED_K_DOOR] = { "Thing %d", "Start place %d", "Monster %d", "Model %d", "Pickup %d", "Look spot %d", "Task %d",
                                                   "Examine point %d", "Memo %d", "Event %d", "Event task %d", "Camera zone %d" };
static const char kEdItemNo[] = "Item %d";
static const char *const kEdDoorName[3] = { "Door %d", "Door to %s", "Door to room %d" };
// a thing's name: an enemy by its kind, a pickup by its item; else what it is and its number in the room
static void EdName(EdThing *t)
{
    const char *s = NULL;
    if (t->kind == ED_K_ENEMY) s = EdEnemyName(t->type, t->variant);
    else {
        s = EdObjectName(t->key);
        if (!s && t->kind == ED_K_PICKUP && t->item) s = EdItemNameOf(t->item);
    }
    if (s) _snprintf(t->name, sizeof t->name - 1, "%s", s);
    else if (t->kind == ED_K_PICKUP && t->item) _snprintf(t->name, sizeof t->name - 1, kEdItemNo, t->item);
    else _snprintf(t->name, sizeof t->name - 1, kEdNumName[t->kind], t->n);
    t->name[sizeof t->name - 1] = 0;
}

// ---------------------------------------------------------------- the things of a room's script
typedef struct { EdThing *out; int max, count, lost; } EdOut;
static EdThing *EdNew(EdOut *o)
{
    EdThing *t;
    if (o->count >= o->max) { ++o->lost; return NULL; }
    t = &o->out[o->count++];
    memset(t, 0, sizeof *t);
    return t;
}
static void EdFlush(EdOut *out, const EdObj *o, int stage, int room, int half, int shared2, int n)
{
    EdThing *t;
    if (!o->kind || !(t = EdNew(out))) return;
    t->kind = (unsigned char)(o->kind > 0 && o->kind < ED_K_DOOR ? o->kind : ED_K_TASK);
    t->n = (unsigned short)n, t->half = (unsigned char)half;
    t->placeVa = o->placeVa, t->turnVa = o->turnVa;
    if (o->hasPlace) {
        memcpy(t->place, o->place, 12);
        t->flags |= ED_F_PLACED;
    }
    if (o->hasTurn) memcpy(&t->turn, &o->turn, 4);
    if (t->kind == ED_K_ENEMY) {
        t->type = (unsigned char)o->type, t->variant = (unsigned char)(o->mode >> 8 & 0xFu);
        t->thereVa = o->thereVa;
    }
    if (t->kind == ED_K_PICKUP && o->hasItem) t->item = (unsigned char)o->item, t->itemVa = o->itemVa;
    t->key = (unsigned)stage * 1000000u + (unsigned)room * 1000u + (shared2 ? 500u : 0u) + (unsigned)n;
    EdJudge(t, o, stage);
    EdName(t);
}
// 1 = good (a room the script does not have gives nothing), 0 = broken
static int EdScript(EdRead rd, void *ctx, int stage, int room, int half, EdOut *out)
{
    unsigned start, other, w, a[4], i, at = 0, found = 0;
    int n = 0, k, shared2;
    EdObj o;
    if (!EdU32(rd, ctx, (half ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4u * (unsigned)stage, &start) ||
        !EdU32(rd, ctx, (half ? ED_SCRIPTS_1 : ED_SCRIPTS_2) + 4u * (unsigned)stage, &other))
        return 0;
    shared2 = half && start != other;  // (a second list of its own: its names are its own)
    if (start < PLC_LO || start >= PLC_HI || (start & 3u)) return 0;
    for (i = (start - PLC_LO) / 4u;; i += (w >> 16) + 1u) {  // SceneScriptSelect: the last start of a room holds
        if (i >= (unsigned)PLC_WORDS || !EdU32(rd, ctx, PLC_LO + 4u * i, &w)) return 0;
        if (w == 0xF0F0F0F0u) break;
        if (i + (w >> 16) >= (unsigned)PLC_WORDS) return 0;
        if ((w & 0xFFFFu) == 0 && w >> 16) {
            if (!EdU32(rd, ctx, PLC_LO + 4u * (i + 1u), &a[0])) return 0;
            if (a[0] == (unsigned)room) at = i + 2u, found = 1;
        }
    }
    if (!found) return 1;
    memset(&o, 0, sizeof o);
    i = at;
    if (i >= (unsigned)PLC_WORDS || !EdU32(rd, ctx, PLC_LO + 4u * i, &w)) return 0;
    if (w == 0xF0F0F0F0u || (w & 0xFFFFu) == 0) return 1;  // an empty room
    for (;;) {
        const unsigned c = w >> 16;
        if (i + c >= (unsigned)PLC_WORDS) return 0;
        for (k = 0; k < 4 && k < (int)c; ++k)
            if (!EdU32(rd, ctx, PLC_LO + 4u * (i + 1u + (unsigned)k), &a[k])) return 0;
        EdCommand(&o, (int)(w & 0xFFFFu), PLC_LO + 4u * (i + 1u), a, k);
        i += c + 1u;
        if (i >= (unsigned)PLC_WORDS || !EdU32(rd, ctx, PLC_LO + 4u * i, &w)) return 0;
        if (w == 0xF0F0F0F0u || (w & 0xFFFFu) == 0) break;
        if ((w & 0xFFFFu) == 1) {
            EdFlush(out, &o, stage, room, half, shared2, n++);
            memset(&o, 0, sizeof o);
            if (n > 0xFFF) return 0;
        }
    }
    EdFlush(out, &o, stage, room, half, shared2, n);
    return 1;
}

// ---------------------------------------------------------------- the doors
typedef struct { unsigned head, rooms, doors, pairs, checks; } EdExitHead;
typedef struct { unsigned char door; int key[5]; float pos[3]; } EdExit;
#define ED_EXIT_MAX 64
static int EdHead(EdRead rd, void *ctx, int stage, EdExitHead *h)  // 1 = read (head 0: the stage has no doors)
{
    unsigned w[4];
    memset(h, 0, sizeof *h);
    if (!EdU32(rd, ctx, ED_EXITS + 4u * (unsigned)stage, &h->head)) return 0;
    if (!h->head) return 1;
    if (!rd(ctx, h->head, w, 16) || w[0] > 255u || w[1] > 255u) return 0;
    h->rooms = w[0], h->doors = w[1], h->pairs = w[2], h->checks = w[3];
    return 1;
}
static int EdRound(float v) { return v > -1e7f && v < 1e7f ? (int)(v + (v < 0 ? -0.5f : 0.5f)) : 0; }
// the exits of one room; -1 = broken
static int EdExits(EdRead rd, void *ctx, const EdExitHead *h, int room, EdExit *e)
{
    unsigned p, i;
    unsigned char num, x[56];
    if (room < 1 || (unsigned)room > h->rooms) return 0;
    if (!EdU32(rd, ctx, h->head + 16u + 4u * (unsigned)(room - 1), &p)) return -1;
    if (!p) return 0;
    if (!rd(ctx, p, &num, 1) || num > ED_EXIT_MAX) return -1;
    for (i = 0; i < num; ++i) {
        float x0, z0, x1, y, z1;
        int a[2], b[2], swap;
        if (!rd(ctx, p + 4u + 56u * i, x, 56)) return -1;
        memcpy(&x0, x, 4), memcpy(&z0, x + 8, 4), memcpy(&x1, x + 16, 4), memcpy(&y, x + 20, 4), memcpy(&z1, x + 24, 4);
        e[i].door = x[12];
        memcpy(e[i].pos, x + 32, 12);
        // the line's key: both ends to 40 units, either way round, the height to 100
        a[0] = EdRound(x0 / 40), a[1] = EdRound(z0 / 40), b[0] = EdRound(x1 / 40), b[1] = EdRound(z1 / 40);
        swap = a[0] > b[0] || (a[0] == b[0] && a[1] > b[1]);
        e[i].key[0] = swap ? b[0] : a[0], e[i].key[1] = swap ? b[1] : a[1];
        e[i].key[2] = swap ? a[0] : b[0], e[i].key[3] = swap ? a[1] : b[1];
        e[i].key[4] = EdRound(y / 100);
    }
    return num;
}
// the lock rows of a door: how many (the first two are given); -1 = broken
static int EdLocks(EdRead rd, void *ctx, int stage, int door, unsigned va[2], unsigned char type[2])
{
    unsigned tab, w[2];
    int i, n = 0;
    if (stage >= 14 || !EdU32(rd, ctx, ED_LOCKS + 4u * (unsigned)stage, &tab)) return -1;
    if (!tab) return 0;
    for (i = 0; i < ED_LOCK_MAX; ++i) {
        const unsigned at = tab + 32u * (unsigned)i;
        if (!rd(ctx, at, w, 4)) return -1;
        if (w[0] == 0xFFFFFFFFu) return n;
        if (!rd(ctx, at + 4u, &w[1], 4)) return -1;
        if (w[0] == (unsigned)door) {
            if (n < 2 && va) va[n] = at, type[n] = (unsigned char)(w[1] <= 6u ? w[1] : 0xFFu);
            ++n;
        }
    }
    return -1;  // (no end)
}
static int EdPair(EdRead rd, void *ctx, const EdExitHead *h, int door, unsigned char room[2])  // 0 = broken
{
    signed char p[2];
    if (!rd(ctx, h->pairs + 2u * (unsigned)(door - 1), p, 2)) return 0;
    room[0] = (unsigned char)(p[0] > 0 ? p[0] : 0), room[1] = (unsigned char)(p[1] > 0 ? p[1] : 0);
    return 1;
}
#define ED_MATE_MORE 0x100      // EdMates: more than fit (not stock): such a doorway is not locked, a part of it would stay open
// the doors that share a line with `door`, seen from its rooms; -1 = broken
static int EdMates(EdRead rd, void *ctx, const EdExitHead *h, int door, const unsigned char room[2], unsigned char mate[ED_MATE_MAX])
{
    EdExit e[ED_EXIT_MAX];
    int s, i, j, k, m, n = 0, more = 0;
    for (s = 0; s < 2; ++s) {
        if (!room[s]) continue;
        if ((k = EdExits(rd, ctx, h, room[s], e)) < 0) return -1;
        for (i = 0; i < k; ++i) {
            if (e[i].door != door) continue;
            for (j = 0; j < k; ++j) {
                if (e[j].door == door || memcmp(e[i].key, e[j].key, sizeof e[i].key)) continue;
                for (m = 0; m < n && mate[m] != e[j].door; ++m) {}
                if (m < n) continue;
                if (n < ED_MATE_MAX) mate[n++] = e[j].door;
                else more = ED_MATE_MORE;
            }
        }
    }
    return n | more;
}
static void EdJudgeDoor(EdThing *t, int stage, int matesLockable)
{
    const int two = t->rooms[0] && t->rooms[1];
    const int rows = t->rows;
    t->why[ED_CH_MOVE] = t->why[ED_CH_TURN] = ED_W_DOORSTILL;
    t->why[ED_CH_AWAY] = ED_W_ONLYMONSTER, t->why[ED_CH_ITEM] = ED_W_ONLYPICKUP;
    t->why[ED_CH_LOCK] = t->why[ED_CH_OPEN] = ED_OK;
    if (!two) t->why[ED_CH_LOCK] = t->why[ED_CH_OPEN] = ED_W_NOROOM;
    else if (!rows || rows > 2) t->why[ED_CH_LOCK] = t->why[ED_CH_OPEN] = ED_W_NOLOCK;  // (more than two rows: not stock)
    else if (t->flags & ED_F_NEVER) t->why[ED_CH_LOCK] = ED_W_SHUT, t->why[ED_CH_OPEN] = ED_W_NEVER;
    else if (t->flags & ED_F_SWAPPED) {
        t->why[ED_CH_OPEN] = (unsigned char)(matesLockable ? ED_W_SWAPLOCK : ED_W_SWAP);
        t->why[ED_CH_LOCK] = (unsigned char)(matesLockable ? ED_OK : ED_W_SWAP);
    }
    if (stage == 1) t->why[ED_CH_LOCK] = t->why[ED_CH_OPEN] = ED_W_R302;  // v3.114.0 B1: its rooms are one flat, the story walks through it
}
// the doors with this room on a side; 0 = broken (the ones added so far stay)
static int EdDoors(EdRead rd, void *ctx, int stage, int room, int half, EdOut *out)
{
    EdExitHead h;
    EdExit mine[ED_EXIT_MAX];
    int door, nm, i, j, spots = 0, first = out->count;
    if (!EdHead(rd, ctx, stage, &h)) return 0;
    if (!h.head) return 1;
    if ((nm = EdExits(rd, ctx, &h, room, mine)) < 0) return 0;
    for (door = 1; door <= (int)h.doors; ++door) {
        unsigned char r[2], type[2] = { 0, 0 };
        unsigned va[2] = { 0, 0 }, check = 0;
        int rows, mates, lockable = 1, k, same, other;
        EdThing *t;
        const char *to;
        if (!EdPair(rd, ctx, &h, door, r)) return 0;
        if (r[0] != room && r[1] != room) continue;
        if ((rows = EdLocks(rd, ctx, stage, door, va, type)) < 0) return 0;
        if (!EdU32(rd, ctx, h.checks + 4u * (unsigned)(door - 1), &check)) return 0;
        if (!(t = EdNew(out))) continue;
        t->group = ED_GROUP_DOOR, t->kind = ED_K_DOOR, t->n = (unsigned short)door, t->half = (unsigned char)half;
        t->rooms[0] = r[0], t->rooms[1] = r[1];
        t->rows = (unsigned char)(rows > 255 ? 255 : rows);
        for (k = 0; k < 2; ++k) t->rowVa[k] = va[k], t->rowType[k] = type[k];
        if (check) t->flags |= ED_F_CHECK;
        for (k = 0; k < rows && k < 2; ++k) {
            if (type[k] == 3 || type[k] == 4) t->flags |= ED_F_NEVER;
            if (type[k] == 1 || type[k] == 2) t->flags |= ED_F_KEYDOOR;
        }
        if ((mates = EdMates(rd, ctx, &h, door, r, t->mate)) < 0) return 0;
        if (mates & ED_MATE_MORE) lockable = 0, mates &= ~ED_MATE_MORE;
        t->nMates = (unsigned char)mates;
        if (mates) t->flags |= ED_F_SWAPPED;
        for (k = 0; k < mates; ++k) {  // locked all together, or not at all: every one of them needs a row
            const int mr = EdLocks(rd, ctx, stage, t->mate[k], NULL, NULL);
            if (mr < 0) return 0;
            if (!mr) lockable = 0;
        }
        for (i = 0; i < nm; ++i)
            if (mine[i].door == door) {
                memcpy(t->place, mine[i].pos, 12);
                t->flags |= ED_F_PLACED;
                // the number of the shared line in this room: the same number for the doors on it
                for (j = 0; j < nm; ++j)
                    if (mine[j].door != door && !memcmp(mine[i].key, mine[j].key, sizeof mine[i].key)) break;
                if (j < nm) {
                    for (k = first; k < out->count - 1; ++k) {
                        for (j = 0; j < nm; ++j)
                            if (mine[j].door == out->out[k].n && !memcmp(mine[i].key, mine[j].key, sizeof mine[i].key)) break;
                        if (j < nm && out->out[k].spot) break;
                    }
                    t->spot = (unsigned char)(k < out->count - 1 ? out->out[k].spot : ++spots);
                }
                break;
            }
        EdJudgeDoor(t, stage, lockable);
        other = r[0] == room ? r[1] : r[0];
        if (!r[0] || !r[1]) _snprintf(t->name, sizeof t->name - 1, kEdDoorName[0], door);
        else if ((to = EdRoomWords(stage, other)) != NULL) _snprintf(t->name, sizeof t->name - 1, kEdDoorName[1], to);
        else _snprintf(t->name, sizeof t->name - 1, kEdDoorName[2], other);
        t->name[sizeof t->name - 1] = 0;
        // two doors of one room with the same words get a number
        for (k = first, same = 1; k < out->count - 1; ++k) {
            const size_t len = strlen(t->name);
            if (!strncmp(out->out[k].name, t->name, len) && (!out->out[k].name[len] || !strncmp(out->out[k].name + len, " (", 2))) ++same;
        }
        if (same > 1) {
            const size_t len = strlen(t->name);
            _snprintf(t->name + len, sizeof t->name - 1 - len, " (%d)", same);
        }
    }
    return 1;
}

// ---------------------------------------------------------------- the list
// The things of a room (half 0 / 1: before / after the apartment world is completed), then its doors. Gives the number of
// entries in out, or ED_BROKEN when the room scripts cannot be read. *err (may be NULL): 1 = the door tables are broken,
// 2 = out[] was too small.
static int EdListRoom(EdRead rd, void *ctx, int stage, int room, int half, EdThing *out, int max, int *err)
{
    EdOut o;
    int bad = 0;
    if (err) *err = 0;
    if (stage < 0 || stage >= ED_STAGES || room < 0 || room > 255) return 0;
    o.out = out, o.max = max, o.count = 0, o.lost = 0;
    if (!EdScript(rd, ctx, stage, room, half ? 1 : 0, &o)) return ED_BROKEN;
    if (room && !EdDoors(rd, ctx, stage, room, half ? 1 : 0, &o)) bad |= 1;
    if (o.lost) bad |= 2;
    if (err) *err = bad;
    return o.count;
}
// ---------------------------------------------------------------- v3.113.0: new enemies and pickups
// The two lines on top of "Things in this room"
typedef struct { int sort, on; const char *name, *why; } EdAddLine;  // on 0 = grey, why says why
#define ED_ADDS 2
static const char *const kEdAddName[ED_ADDS] = { "New enemy", "New pickup" };  // [sort]
static const char kEdNewName[] = "New %s %d";  // v3.114.0 C1: a new thing's name and its number
// have[0 .. n): all new things of the editor's list (EdnNthList); bit: see EdnCanAdd (may be NULL)
static void EdListAdds(int stage, int room, const NthThing *have, int n, EdnBit bit, void *ctx, EdAddLine out[ED_ADDS])
{
    int sort;
    for (sort = NTH_ENEMY; sort <= NTH_ITEM; ++sort) {
        const int why = EdnCanAdd(stage, room, sort, have, n, bit, ctx, NULL);
        out[sort].sort = sort, out[sort].on = !why, out[sort].name = kEdAddName[sort], out[sort].why = kEdnWhy[why];
    }
}
// EdThing.n of a new thing: above every object and door number of the game
#define EDN_ENTRY_N(sort, slot) (0x8000 | (sort) << 8 | (slot))
static int EdnSortOf(const EdThing *t) { return t->kind == ED_K_PICKUP ? NTH_ITEM : NTH_ENEMY; }
static int EdnSlotOf(const EdThing *t) { return t->n & 0xFF; }
// The room's new things as entries of the list, behind EdListRoom's: "New Sniffer Dog 1" (numbered per name). have[0 .. n):
// in the file's order (EdnFrom, NthRead). why: ED_OK = the editor's own, ED_W_PACK = of a pack this editor did not make.
// Gives how many were written
static int EdListNew(const NthThing *have, int n, int stage, int room, int half, int why, EdThing *out, int max)
{
    int i, k, count = 0;
    for (i = 0; i < n && count < max; ++i) {
        const NthThing *h = &have[i];
        const char *name = EdnKindName(h->sort, EdnValue(h, EDN_WHAT));
        EdThing *t = &out[count];
        int same = 1;
        if (h->world != stage || h->room != room || !name) continue;
        memset(t, 0, sizeof *t);
        t->kind = (unsigned char)(h->sort == NTH_ITEM ? ED_K_PICKUP : ED_K_ENEMY);
        t->group = (unsigned char)(h->sort == NTH_ITEM ? ED_GROUP_PICKUP : ED_GROUP_ENEMY);
        t->half = (unsigned char)(half != 0);
        t->n = (unsigned short)EDN_ENTRY_N(h->sort, h->slot);
        t->flags = ED_F_NEW | ED_F_PLACED;
        if (h->sort == NTH_ITEM) t->item = h->item, t->flags |= ED_F_PLAIN;
        else t->type = h->type, t->variant = h->look;
        if (h->visit && h->visit != (half ? 2 : 1)) t->flags |= ED_F_NOTNOW;
        t->place[0] = (float)h->x, t->place[1] = (float)h->y, t->place[2] = (float)h->z;
        t->turn = (float)(h->turn > 180 ? h->turn - 360 : h->turn) * 3.14159265358979f / 180.0f;
        t->why[ED_CH_MOVE] = t->why[ED_CH_TURN] = t->why[ED_CH_AWAY] = (unsigned char)why;
        t->why[ED_CH_ITEM] = (unsigned char)(h->sort != NTH_ITEM ? ED_W_ONLYPICKUP : why);
        t->why[ED_CH_LOCK] = t->why[ED_CH_OPEN] = ED_W_ONLYDOOR;
        for (k = 0; k < count; ++k)
            if ((out[k].kind == t->kind && out[k].type == t->type && out[k].variant == t->variant && out[k].item == t->item)) ++same;
        _snprintf(t->name, sizeof t->name - 1, kEdNewName, name, same);
        ++count;
    }
    return count;
}
#endif
