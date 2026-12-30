// v3.48 RZ348: the Randomizer's pure part (no game memory): the [Randomizer] ini texts, the seed, the room-script scan
// (0x52C4C0 / 0x52CA00 / 0x52C530's rules over a window of memory), the plain-pickup and weapon-spot rules, the stock
// tables, the plans (Shuffle / Random) and the hashes. src/randomizer.inc runs it on the game's .data;
// test/rando_sim_test.c runs it on the stock exe (SH4Decomp orig/sh4.exe) and on small made-up scripts.
// Plan: staging/v348_feedback/w3_rando/PLAN.md (round 2: weapons, the look, Change Each Visit).
//
// Facts (checked against the stock exe by tools/rz_scan.py and the native test, 2026-11-25):
// - A script is a row of commands {u16 tag, u16 argc, argc words}; tag 0 starts a room (arg 0 = the room), tag 1 the
//   next object (arg 0 = its kind; 4 = an item pickup, with the event-object functions 0x4CF330 / 0x4CF4B0 / 0x4CF0C0 /
//   0x4CF350), 0xF0F0F0F0 ends the stage's script. The room runner steps the room's first command before its loop, so a
//   tag 1 there flushes nothing; the room's end flushes the last object. The object number n counts every flush.
// - A pickup's item (ObjInfo +0x1C) comes from tag 0x0F or 0x29 (arg 0) or 0x0A (arg 2); +0x14 / +0x18 its model /
//   texture (0x0A args 0-1, 0x0B / 0x0D / 0x24, 0x0C / 0x0E); +0x54 its own event record (0x18; 0x20 arg 0); +0x40 the
//   taken bit (0x1B / 0x25, read as a short). Tags 2-7 replace the object's functions.
// - EventTaskInit 0x4D0500 (ev_4d0500.c): a kind-4 object without its own record gets the default record 0x6184E4 with
//   the item's own pickup script ItemGetPickupScript(item) (table 0x62DD18); with a record, the record's script runs.
//   A pickup script (the twin's event_scripts report 5) is BANK 1; ASK a; CALL_ON_SHOW 50ABE0; CASE 0; NEXT; CASE 1;
//   STOP; SAY b; GIVE item; STOP: the prompt (a, b) and the GIVE are the script's. So the item word AND the script decide
//   what is offered and given: a spot with a record of its own needs its record word patched with the item.
// - The look (round 2, from the code): the model is ItemGetModelFile / ItemGetTextureFile(item) when the object names
//   none (EventObjectInit 0x4CF4B0), its scale gItemFloatTable(item) (EventObjectDraw 0x4CF350, item = obj->item); the
//   zone's size is the object's own (cmd 0x14) or, with zone flag 8, the constants 0x62D5B4.. (ActorZoneInit 0x52B8D0):
//   never the item's. So the item word decides the model on the ground, the record / default script the prompt and the
//   GIVE (the inventory): nothing else to patch.
// - EventObjectIsEnabled 0x4CF120 hides an obtained item only outside 1..0x0B (ItemIsObtained 0x4F69C0: the byte
//   0x13D7FF8 + item): a weapon spot whose weapon is obtained is not shown. The taken bit is (stage, room, bit).
// - 273 kind-4 objects in the 17 distinct scripts; 137 plain (RzIsPlain): pistol bullets 46, Nutrition Drink 40, Holy
//   Candle 16, Medical Kit 12, Saint Medallion 8, revolver bullets 5, Ampoule 4, Sword of Obedience 4, silver bullets 2;
//   18 of them in Room 302. 27 weapon spots (RzIsWeaponSpot: a simple record of their own, the weapon in wp_model.bin).
//   The 2nd-half scripts of stages 1..5 repeat the 1st half's pickups on the same (room, taken bit) with the same item.
// - Pickup models: item_model.bin 0xF000F003 (items 1-4, 8-0x0B), wp_model.bin 0xF000F057 (the Sword and every weapon
//   but the Steel Pipe / Spade (file 4) and the Paper-Cutting Knife / Stun Gun (file 0x1C), which are listed in their own
//   rooms only): a weapon moves only when its model is in wp_model.bin (in the world list of stages 1..8).
// - Story checks on weapons (every constant-item call of ItemIsObtained / ItemPocketCount / ItemChestCount in .text):
//   0x4DB050 Knife && Stun Gun (a Room 302 message only), 0x4E0B70 Chainsaw (the condition of the Forest's New Game+
//   Chainsaw, a record with a condition: never touched). No story event needs a weapon; the story weapons (the Pistol
//   and the Steel Pipe of Room 302, the Torch) have keyed records and stay.
#ifndef RANDO_SIM_H
#define RANDO_SIM_H
#include <string.h>
#include <stdlib.h>

// ---------------------------------------------------------------- settings
// v3.65 RZ365R (staging\v365_rando\DESIGN.md r4 section 1; V365_LAYOUT.md L365-1): Items Off / Same World / All Worlds
// (v3.64's Shuffle / Random are read and rewritten once: Shuffle -> Same World, Random -> All Worlds; the draw is the Item
// Types weights' now), Include Room Off / On (was Room 302 Items Off / Shuffle / Random), Special Items retired (Candles,
// Medallions and Swords are Item Types weights), Reroll Off / By World / By Room (Off new), One Weapon Mode.
enum { RZI_OFF, RZI_WORLD, RZI_ALL, RZI_N };  // v3.65 RZ365R: was RZI_SHUFFLE / RZI_RANDOM (the same numbers)
// v3.65 MERGE: W-R's COMPAT aliases RZI_SHUFFLE / RZI_RANDOM are deleted (W-B's plan code and the tests use RZI_WORLD / RZI_ALL)
// the user's answers (2026-11-25): Items Random, Keep Specials Off (candles, medallions and swords are mixed in), Room 302
// In; round 2: Change Each Visit On
// v3.56 RI356 (the user's QA of v3.55, improvements 12, 13, 16; the session's decisions): the same answers in the new rows:
//   [Randomizer] Specials On / Off (was KeepSpecials, the meaning turned: Specials On = they are drawn too = KeepSpecials
//   Off), Room302 Off / Shuffle / Random (was Out / In: In = drawn like Items), Reroll By Room / By World (was PerVisit
//   On / Off: On = By Room; Off, one fixed draw a seed, is folded into By World). Each old value is read once and migrated.
// v3.65 RZ365R: the user's Q1 (2026-12-01): Items Same World; Include Room On (v3.64's Room 302 Items Random); Reroll By
//   Room (Codex L365-02: the default stays, Off is new and only set by choice); One Weapon Mode Off (Q6: weapons stay out)
#define RZ_ITEMS_DEFAULT RZI_OFF     // v3.79 E1: Off for a new install (was Same World, v3.65 RZ365R)
#define RZ_INCL_DEFAULT 0            // v3.79 E1: [Randomizer] IncludeRoom Off for a new install (was On)
#define RZ_ONEWPN_DEFAULT 0          // v3.65 RZ365R: [Randomizer] OneWeaponWeapons Off
#define RZ_LIMITS_DEFAULT 1          // v3.69 P4: [Randomizer] WeaponLimits Safe (0) / Off (1)  // v3.79 R4: Off for a new install (was Safe)
static const char *const kRzLimitsName[2] = { "Safe", "Off" };
// v3.70 P4: [Randomizer] StoryGhosts 0 Story (default) / 1 Any Time (R1_STORY_GHOSTS.md 5); the ini holds 0 / 1, the words
// Story / Any Time / AnyTime are read too (case-insensitive, trimmed); else -1 (the caller keeps the default and logs)
#define RZ_GHOSTS_DEFAULT 0
static const char *const kRzGhostsIni[2] = { "0", "1" };
static int RzGhostsOfText(const char *s)
{
    static const char *const kW[5] = { "0", "1", "Story", "Any Time", "AnyTime" };
    static const int kV[5] = { 0, 1, 0, 1, 1 };
    int k, i;
    while (s && (*s == ' ' || *s == '	')) ++s;
    for (k = 0; s && k < 5; ++k) {
        const char *n = kW[k];
        for (i = 0; n[i] && s[i] && (s[i] | 0x20) == (n[i] | 0x20); ++i) {}
        if (!n[i]) {
            const char *e = s + i;
            while (*e == ' ' || *e == '	') ++e;
            if (!*e) return kV[k];
        }
    }
    return -1;
}
static int RzLimitsOfText(const char *s)  // Safe / Off (case-insensitive, trimmed), else -1 (the caller keeps the default and logs)
{
    int k, i;
    while (s && (*s == ' ' || *s == '	')) ++s;
    for (k = 0; s && k < 2; ++k) {
        const char *n = kRzLimitsName[k];
        for (i = 0; n[i] && s[i] && (s[i] | 0x20) == (n[i] | 0x20); ++i) {}
        if (!n[i]) {
            const char *e = s + i;
            while (*e == ' ' || *e == '	') ++e;
            if (!*e) return k;
        }
    }
    return -1;
}
enum { RZR_ROOM, RZR_WORLD, RZR_OFF, RZR_N };  // v3.56 RI356: Reroll Visits By Room / By World  // v3.65 RZ365R: + Off (2)
#define RZ_REROLL_DEFAULT RZR_OFF    // v3.79 E1: Off for a new install (was By Room, v3.56 RI356)
static const char *const kRzItemsName[RZI_N] = { "Off", "Same World", "All Worlds" };  // v3.65 RZ365R: the ini words (were Shuffle / Random)
static const char *const kRzKeepName[2] = { "Off", "On" };  // (every On / Off value: Include Room, One Weapon Mode; Monsters' and the looks' logs)
// v3.56 RI356's Room302 words: v3.65 RZ365R: no longer a setting (RzInclOfRoom302 migrates the key); kept for RzR302Parse,
// which only test\rando_sim_test.c's v3.56 cases still call
static const char *const kRzR302Name[3] = { "Off", "Shuffle", "Random" };
static const char *const kRzRerollName[RZR_N] = { "By Room", "By World", "Off" };  // v3.56 RI356  // v3.65 RZ365R: + Off
// v3.65 RZ365R: the Reroll row lists Off / By World / By Room (the layout's order): row index <-> value (as kRmRowMode)
static const int kRzRerollRow[RZR_N] = { RZR_OFF, RZR_WORLD, RZR_ROOM };
static int RzRerollRowOf(int reroll) { return reroll == RZR_OFF ? 0 : reroll == RZR_WORLD ? 1 : 2; }

static int RzTextIs(const char *s, const char *name)  // whole text, no case, spaces around ignored
{
    size_t n = strlen(name), i;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t') ++s;
    for (i = 0; i < n; ++i) {
        char a = s[i], b = name[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
    }
    for (s += n; *s == ' ' || *s == '\t'; ++s) {}
    return *s == 0;
}
// Items: Off / Same World / All Worlds (also World / SameWorld, All / AllWorlds) or 0 / 1 / 2; v3.64's Shuffle / Random
// read as Same World / All Worlds (RzItemsOld: the caller rewrites them once); -1 = anything else (the caller keeps the
// default and logs it once)  // v3.65 RZ365R
static int RzItemsOld(const char *s) { return RzTextIs(s, "Shuffle") || RzTextIs(s, "Random"); }
static int RzItemsOfText(const char *s)
{
    int v;
    for (v = 0; v < RZI_N; ++v)
        if (RzTextIs(s, kRzItemsName[v])) return v;
    if (RzTextIs(s, "0")) return RZI_OFF;
    if (RzTextIs(s, "1") || RzTextIs(s, "World") || RzTextIs(s, "SameWorld") || RzTextIs(s, "Shuffle")) return RZI_WORLD;
    if (RzTextIs(s, "2") || RzTextIs(s, "All") || RzTextIs(s, "AllWorlds") || RzTextIs(s, "Random")) return RZI_ALL;
    return -1;
}
// Specials (v3.56 RI356; also v3.55's KeepSpecials / PerVisit): On / Off, 1 / 0, Yes / No; -1 = anything else
static int RzOnOffOfText(const char *s)
{
    if (RzTextIs(s, "On") || RzTextIs(s, "1") || RzTextIs(s, "Yes")) return 1;
    if (RzTextIs(s, "Off") || RzTextIs(s, "0") || RzTextIs(s, "No")) return 0;
    return -1;
}
// v3.55's Room302: In / Out (and On / Off, 1 / 0); -1 = anything else (v3.56 RI356: read only to migrate it)
static int RzR302OfText(const char *s)
{
    if (RzTextIs(s, "In")) return 1;
    if (RzTextIs(s, "Out")) return 0;
    return RzOnOffOfText(s);
}
// v3.56 RI356: [Randomizer] Room302 now: Off / Shuffle / Random (and 0 / 2); v3.55's values In / On / Yes / 1 (= drawn like
// Items: items, the Items value in force) and Out / No (= Off) are read too, *old = 1 (the caller writes the new word once).
// -1 = anything else.
static int RzR302Parse(const char *s, int items, int *old)
{
    int v = RzItemsOfText(s);
    *old = 0;
    if (v >= 0 && !RzTextIs(s, "1")) return v;  // Off, Shuffle, Random, 0, 2
    v = RzR302OfText(s);
    if (v < 0) return -1;
    *old = 1;
    return v ? (items >= RZI_OFF && items < RZI_N ? items : RZ_ITEMS_DEFAULT) : RZI_OFF;
}
// v3.56 RI356: [Randomizer] Reroll: By Room / By World (also Room / World, ByRoom / ByWorld); -1 = anything else
// v3.65 RZ365R: + Off (one draw, the weights exactly). "On" / "No" stay unknown (v3.55's PerVisit words, its own key).
static int RzRerollOfText(const char *s)
{
    if (RzTextIs(s, "By Room") || RzTextIs(s, "ByRoom") || RzTextIs(s, "Room")) return RZR_ROOM;
    if (RzTextIs(s, "By World") || RzTextIs(s, "ByWorld") || RzTextIs(s, "World")) return RZR_WORLD;
    if (RzTextIs(s, "Off")) return RZR_OFF;  // v3.65 RZ365R
    return -1;
}
// v3.56 RI356: the migrations of v3.55's keys (old value -> new value)
static int RzSpecialsOfKeep(int keep) { return keep ? 0 : 1; }                // KeepSpecials On = they stay = Specials Off
static int RzRerollOfPerVisit(int perVisit) { return perVisit ? RZR_ROOM : RZR_WORLD; }  // On = every visit; Off -> By World
// v3.65 RZ365R: v3.64's [Randomizer] Room302 (Off / Shuffle / Random, 0 / 1 / 2, and v3.55's In / Out / On / Off / Yes /
// No) read once into IncludeRoom: 1 = On (Shuffle, Random, In, On, Yes, 1, 2), 0 = Off (Off, Out, No, 0), -1 = anything else
static int RzInclOfRoom302(const char *s)
{
    if (RzTextIs(s, "Shuffle") || RzTextIs(s, "Random") || RzTextIs(s, "2")) return 1;
    return RzR302OfText(s);
}
// v3.65 RZ365R: the pure parts of randomizer.inc's settings (test\rzset_test.c)
// Reroll's two layers (DESIGN 1 / 5): By Room counts the room's entries, By World the world visit, Off none (v1's fixed
// draw, salt 0); the looks' and the monsters' "per visit" is By Room only (RZ_PERVISIT_ON)
static unsigned RzVisitSaltOf(int reroll, unsigned roomCount, unsigned world)
{
    return reroll == RZR_ROOM ? roomCount : reroll == RZR_WORLD ? world : 0u;
}
static int RzRerollPerVisit(int reroll) { return reroll == RZR_ROOM; }
static int RzRerollOn(int reroll) { return reroll == RZR_ROOM || reroll == RZR_WORLD; }  // the weights are redrawn too
// the game mode (0x13D1AA0: 0 normal, 1 One Weapon, 2 the third mode) only in a game (the top mode [0x1236D4C] 6); the
// title (3), its Options (5) and anything else: 0. A value out of range: 0 (*bad = 1, the caller logs it once).
#define RZ_TOP_GAME 6
static int RzGameModeOf(int topMode, unsigned raw, int *bad)
{
    if (bad) *bad = 0;
    if (topMode != RZ_TOP_GAME) return 0;
    if (raw > 2u) {
        if (bad) *bad = 1;
        return 0;
    }
    return (int)raw;
}
// One Weapon (DESIGN 1, Q6): a One Weapon game keeps weapons out of the draws and drops unless One Weapon Mode is On
static int RzWeaponsOutOf(int gameMode, int oneWpn) { return gameMode == 1 && !oneWpn; }
// A New Game's fresh seed (Q2; DESIGN 1): rolled at the first room load whose kind is "the first room after a reset"
// (worldvisit.inc WV_FIRST: gEnemyManager.stage -1, no save applied; a load is -2 = WV_LOAD and never rolls), once for
// that room load: n = the room-load counter (its id), *last = the counter of the last roll (-1 = none). 1 = roll now.
static int RzNewGameDue(int firstKind, int enabled, long long n, long long *last)
{
    if (!firstKind || !enabled || n == *last) return 0;
    *last = n;
    return 1;
}
// v3.75 R1 (U-2; the user: "Let Roll Now and the Reroll rows win over a loaded save."): the seed pin, hidden [Randomizer]
// SeedPinned (written with the seed). Roll Now and a Seed changed by hand in the ini while the game runs (RzIniReread: it
// differs from the seed in force, which is what the dll last wrote) pin the seed; a New Game's fresh seed unpins it; a load
// leaves the pin as it is. While pinned a load keeps the seed in force (the save takes it at its next save); not pinned =
// v3.74: the save's kept seed comes back. saved 0 = no seed kept for that save: the seed in force stays.
enum { RZ_PIN_ROLL_NOW, RZ_PIN_HAND_SEED, RZ_PIN_NEW_GAME, RZ_PIN_LOAD };
static int RzSeedPinAfter(int pinned, int event)
{
    return event == RZ_PIN_ROLL_NOW || event == RZ_PIN_HAND_SEED ? 1 : event == RZ_PIN_NEW_GAME ? 0 : pinned != 0;
}
static unsigned RzSeedOfLoad(unsigned inForce, unsigned saved, int pinned) { return pinned || !saved ? inForce : saved; }
// v3.65 FIX1 R4: the seed each save was made with (randomizer.inc RzSeedOnSave / RzSeedOnLoad; the side file
// save\SH4Refined_seeds.dat). Keyed as the followers' / pins' side files (enmfollow.inc EfKeyOf: the CRC-32 of the image's
// enemy block, its game time, stage and room), RZ_SD_N entries, the oldest goes; the same key is one entry (the newest
// seed). File: "RZSD", version 1, count, then count x {crc, time, stage, room, seed, stamp} (6 little-endian words).
// v3.65 FIX2 R365P2A-WR-001: two save slots written from the same state (save A, Roll Now, save B before the game time moves)
// had one key, so B's seed replaced A's. The key now has `where`, the save slot the image was written to: RZ_SD_LIST(bank,
// slot) for the game's save list (Save Banks' bank, 1 = sh4.sav; slot 0..29), RZ_SD_QUICK(k) for Quick Save's qs<k+1>.bin,
// 0 for the game's own snapshot (every save, Quick Save and room checkpoint builds one; a Continue after death loads it) and
// for every entry of a version-1 file (read as before). A slot holds one save: a put under a slot drops that slot's older
// entry. A load looks for its slot's entry first, then the image's snapshot entry (where 0). Full: the oldest snapshot
// entry goes first (room checkpoints make many), a slot's entry only when no snapshot entry is left. File version 2: count x
// {crc, time, stage, room, where, seed, stamp} (7 words); version 1 files are still read.
#define RZ_SD_N 256
#define RZ_SD_MAGIC 0x44535A52u  // "RZSD"
#define RZ_SD_VER 2u             // v3.65 FIX2 R365P2A-WR-001: + where (version 1 read too)
#define RZ_SD_VER1 1u
#define RZ_SD_HEAD 12
#define RZ_SD_ENT 28   // v3.65 FIX2 R365P2A-WR-001 (version 2)
#define RZ_SD_ENT1 24  // version 1
#define RZ_SD_SLOTS 30      // the game's save list (0x13D1A04 / 0x13D1A0C: 0..29)
#define RZ_SD_BANKS 999     // Save Banks' highest bank (savebanks.inc SB_MAX)
#define RZ_SD_QSLOTS 3      // quicksave.inc QS_SLOTS
#define RZ_SD_LIST(bank, slot) (0x01000000u | (unsigned)(bank) << 8 | (unsigned)(slot))
#define RZ_SD_QUICK(k) (0x02000000u | (unsigned)(k))
typedef struct { unsigned crc, time; int stage, room; unsigned where; } RzSdKey;
typedef struct { RzSdKey key; unsigned seed, stamp; int used; } RzSdEnt;
typedef struct { RzSdEnt e[RZ_SD_N]; unsigned stamp; } RzSdStore;
static int RzSdKeySame(const RzSdKey *a, const RzSdKey *b)
{
    return a->crc == b->crc && a->time == b->time && a->stage == b->stage && a->room == b->room && a->where == b->where;
}
// v3.65 FIX2 R365P2A-WR-001: a where's words for the log ("slot 3 of bank 2", "quick save 1", "the game's snapshot")
static const char *RzSdWhereName(unsigned where, char *out, int n)
{
    if (!out || n < 1) return "";
    if ((where >> 24) == 1) sprintf_s(out, (size_t)n, "slot %u of bank %u", (where & 0xFF) + 1, (where >> 8) & 0xFFFF);
    else if ((where >> 24) == 2) sprintf_s(out, (size_t)n, "quick save %u", (where & 0xFF) + 1);
    else strcpy_s(out, (size_t)n, "the game's snapshot");
    return out;
}
static int RzSdWhereOk(unsigned where)
{
    const unsigned kind = where >> 24, lo = where & 0xFF, bank = (where >> 8) & 0xFFFF;
    return !where || (kind == 1 && lo < RZ_SD_SLOTS && bank >= 1 && bank <= RZ_SD_BANKS) || (kind == 2 && lo < RZ_SD_QSLOTS && !bank);
}
// v3.65 FIX2 R365P2A-WR-001: the slot a load's image came from. startMode = gGame.startMode 0xFD5A74 (1 a Load: the save
// list, the Extra Menu's Load Game, Quick Load; 2 a Continue: the snapshot in memory); quick = Quick Load's slot (0 = none
// or its image is not this one); else the save list's slot (0x13D1A0C) of bank `bank` when the catalog in memory has that
// slot used (catUsed) with this image's game time. 0 = none known (the snapshot entry is used).
static unsigned RzSdWhereOfLoad(int startMode, unsigned quick, int bank, int slot, int catUsed, unsigned catTime, unsigned imgTime)
{
    if (startMode != 1) return 0;
    if (quick && RzSdWhereOk(quick)) return quick;
    if (slot < 0 || slot >= RZ_SD_SLOTS || bank < 1 || bank > RZ_SD_BANKS || !catUsed || catTime != imgTime) return 0;
    return RZ_SD_LIST(bank, slot);
}
static int RzSdFind(const RzSdStore *s, const RzSdKey *k)  // the entry's index, -1 = none
{
    int i;
    for (i = 0; i < RZ_SD_N; ++i)
        if (s->e[i].used && RzSdKeySame(&s->e[i].key, k)) return i;
    return -1;
}
static int RzSdCount(const RzSdStore *s)
{
    int i, n = 0;
    for (i = 0; i < RZ_SD_N; ++i) n += s->e[i].used != 0;
    return n;
}
// keep `seed` under k (0 is never a seed: refused); stamp 0 = the next stamp. Returns the slot, -1 = refused
static int RzSdPut(RzSdStore *s, const RzSdKey *k, unsigned seed, unsigned stamp)
{
    int i, at = RzSdFind(s, k);
    if (!seed || !RzSdWhereOk(k->where)) return -1;  // v3.65 FIX2 R365P2A-WR-001: + a where that is no slot
    if (k->where)  // v3.65 FIX2 R365P2A-WR-001: a slot holds one save: its older entry goes
        for (i = 0; i < RZ_SD_N; ++i)
            if (s->e[i].used && i != at && s->e[i].key.where == k->where) s->e[i].used = 0;
    for (i = 0; at < 0 && i < RZ_SD_N; ++i)
        if (!s->e[i].used) at = i;
    if (at < 0) {  // full: the oldest goes (v3.65 FIX2 R365P2A-WR-001: the oldest snapshot entry, while there is one)
        int snap = -1;
        at = 0;
        for (i = 1; i < RZ_SD_N; ++i)
            if (s->e[i].stamp < s->e[at].stamp) at = i;
        for (i = 0; i < RZ_SD_N; ++i)
            if (!s->e[i].key.where && (snap < 0 || s->e[i].stamp < s->e[snap].stamp)) snap = i;
        if (snap >= 0) at = snap;
    }
    if (!stamp) stamp = ++s->stamp;
    else if (stamp > s->stamp) s->stamp = stamp;
    s->e[at].key = *k, s->e[at].seed = seed, s->e[at].stamp = stamp, s->e[at].used = 1;
    return at;
}
static void RzSdPutU32(unsigned char *p, unsigned v) { p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8), p[2] = (unsigned char)(v >> 16), p[3] = (unsigned char)(v >> 24); }
static unsigned RzSdU32(const unsigned char *p) { return (unsigned)p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
// the store into out (n bytes): the bytes written, 0 = does not fit
static int RzSdPack(const RzSdStore *s, unsigned char *out, int n)
{
    const int count = RzSdCount(s);
    int i, at = RZ_SD_HEAD;
    if (!out || n < RZ_SD_HEAD + count * RZ_SD_ENT) return 0;
    RzSdPutU32(out, RZ_SD_MAGIC), RzSdPutU32(out + 4, RZ_SD_VER), RzSdPutU32(out + 8, (unsigned)count);
    for (i = 0; i < RZ_SD_N; ++i) {
        const RzSdEnt *e = &s->e[i];
        if (!e->used) continue;
        RzSdPutU32(out + at, e->key.crc), RzSdPutU32(out + at + 4, e->key.time), RzSdPutU32(out + at + 8, (unsigned)e->key.stage);
        RzSdPutU32(out + at + 12, (unsigned)e->key.room), RzSdPutU32(out + at + 16, e->key.where);  // v3.65 FIX2 R365P2A-WR-001
        RzSdPutU32(out + at + 20, e->seed), RzSdPutU32(out + at + 24, e->stamp);
        at += RZ_SD_ENT;
    }
    return at;
}
// a file's bytes into an empty store: the entries read, -1 = not such a file (wrong head, count or size: nothing read)
// v3.65 FIX2 R365P2A-WR-001: version 2 (7 words an entry) or version 1 (6 words, where 0: the entries of v3.65 FIX1's builds)
static int RzSdUnpack(RzSdStore *s, const unsigned char *b, int n)
{
    unsigned count, ver;
    int i, ent;
    memset(s, 0, sizeof *s);
    if (!b || n < RZ_SD_HEAD || RzSdU32(b) != RZ_SD_MAGIC) return -1;
    ver = RzSdU32(b + 4);
    if (ver != RZ_SD_VER && ver != RZ_SD_VER1) return -1;
    ent = ver == RZ_SD_VER ? RZ_SD_ENT : RZ_SD_ENT1;
    count = RzSdU32(b + 8);
    if (count > RZ_SD_N || n != RZ_SD_HEAD + (int)count * ent) return -1;
    for (i = 0; i < (int)count; ++i) {
        const unsigned char *p = b + RZ_SD_HEAD + i * ent;
        const int w = ver == RZ_SD_VER ? 4 : 0;  // (the seed and stamp words after `where`)
        RzSdKey k;
        k.crc = RzSdU32(p), k.time = RzSdU32(p + 4), k.stage = (int)RzSdU32(p + 8), k.room = (int)RzSdU32(p + 12);
        k.where = w ? RzSdU32(p + 16) : 0;
        RzSdPut(s, &k, RzSdU32(p + 16 + w), RzSdU32(p + 20 + w) ? RzSdU32(p + 20 + w) : 1u);  // (a seed 0 / a bad where is dropped)
    }
    return RzSdCount(s);
}
// v3.65 FIX2 R365P2A-WR-001: a load's entry: the image's key k under k->where (its slot) first, then under where 0 (the
// image's snapshot entry; every entry of a version-1 file). -1 = none; *fell = 1 when the slot had none and where 0 answered.
static int RzSdFindLoad(const RzSdStore *s, const RzSdKey *k, int *fell)
{
    RzSdKey k0 = *k;
    int at = RzSdFind(s, k);
    if (fell) *fell = 0;
    if (at >= 0 || !k->where) return at;
    k0.where = 0;
    at = RzSdFind(s, &k0);
    if (at >= 0 && fell) *fell = 1;
    return at;
}
// v3.65 FIX4 R365-F23-001: a save of the game's list binds its slot only once the slot's image is written. The catalog write
// (savebanks.inc sb_catwr_c) comes before the image write (SaveWriteGlobalAndSlot 0x56F2A0 / 0x56F370 step 2), so the bind
// waits there (RzSdPend) and the game's own result word says how the write ended: the save menu stores the step's result
// r in 0x13D1A80 (save_56f4e0.c states 0x7A / 0x98, only when r != 1: 0 written, < 0 failed; states 0x12C / 0x12D then
// test r < 0 and empty the catalog's entry). RZ_SD_WRITING (1, a value the game never stores there) is put in the word as
// the bind waits. RzSdPendApply: 0 = still writing (nothing done), 1 = written (the seed kept under the slot: the slot's
// older entry goes), -1 = failed (nothing kept: the slot's older entry stays with the image still in the slot).
#define RZ_SD_WRITING 1
typedef struct { int on; RzSdKey key; unsigned seed; } RzSdPend;
static int RzSdPendStep(const RzSdPend *p, int result)
{
    if (!p || !p->on || result == RZ_SD_WRITING) return 0;
    return result < 0 ? -1 : 1;
}
static int RzSdPendApply(RzSdStore *s, RzSdPend *p, int result)
{
    const int st = RzSdPendStep(p, result);
    if (!st) return 0;
    p->on = 0;
    if (st > 0 && RzSdPut(s, &p->key, p->seed, 0) < 0) return -1;  // (a seed 0 / a bad slot: never staged)
    return st;
}
// a hidden [Randomizer] number key: digits only (spaces around), lo..hi; else def (*bad = 1 when text was there)
static int RzIntOfText(const char *s, int lo, int hi, int def, int *bad)
{
    long v = 0;
    int digits = 0;
    if (bad) *bad = 0;
    if (!s) return def;
    while (*s == ' ' || *s == '\t') ++s;
    if (!*s) return def;
    for (; *s >= '0' && *s <= '9' && digits < 9; ++s, ++digits) v = v * 10 + (*s - '0');
    while (*s == ' ' || *s == '\t') ++s;
    if (*s || !digits || v < lo || v > hi) {
        if (bad) *bad = 1;
        return def;
    }
    return (int)v;
}
// v3.56 RI356: the Items mode a stage draws with: Room 302 (stages 1 / 10) has its own row now
// v3.65 RZ365B (DESIGN.md r4 sections 1, 3): Include Room On = Room 302 draws with the Items mode, Off = Room 302 keeps its
// pickups (was v3.56's own Room 302 Items mode)
static int RzStageMode(int stage, int items, int includeRoom)
{
    return stage == 1 || stage == 0x0A ? (includeRoom ? items : RZI_OFF) : items;
}
// Seed: a decimal 1..4294967295 (spaces around allowed); 0 = missing, 0, or not a number (the caller rolls one)
static unsigned RzSeedOfText(const char *s)
{
    unsigned long long v = 0;
    int digits = 0;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t') ++s;
    for (; *s >= '0' && *s <= '9'; ++s) {
        v = v * 10u + (unsigned)(*s - '0');
        if (v > 0xFFFFFFFFull || ++digits > 10) return 0;
    }
    while (*s == ' ' || *s == '\t') ++s;
    return *s || !digits ? 0u : (unsigned)v;
}

// ---------------------------------------------------------------- hashes (lowbias32, as drops.inc; another constant)
#define RZ_SEED_SALT 0x52A3D348u
static unsigned RzMix(unsigned h)
{
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    h ^= h >> 16;
    return h;
}
static unsigned RzHash4(unsigned a, unsigned b, unsigned c, unsigned d)
{
    unsigned h = RzMix(RZ_SEED_SALT ^ a);
    h = RzMix(h + 0x9E3779B9u + b);
    h = RzMix(h ^ (c * 0x85EBCA6Bu));
    return RzMix(h + d);
}
// a new seed from some entropy (never 0: 0 = "roll one")
static unsigned RzSeedRoll(unsigned a, unsigned b, unsigned c)
{
    const unsigned s = RzHash4(a, b, c, 0x5EEDu);
    return s ? s : 0x13579BDu;
}

// ---------------------------------------------------------------- items
#define RZ_ITEM_CANDLE 4
#define RZ_ITEM_SWORD 5
#define RZ_ITEM_MEDALLION 8
#include "weights_sim.h"  // v3.105.0 EILEEN WPN: (moved up: WtWpnBit, WT_N_HENRY)
#define RZ_ITEM_N 0x85  // item ids 0..0x35 (the consumables and Henry's weapons)  // v3.105.0 EILEEN WPN: + Eileen's 0x80..0x84 (was 0x36)
static int RzIsSpecial(int item) { return item == RZ_ITEM_CANDLE || item == RZ_ITEM_SWORD || item == RZ_ITEM_MEDALLION; }
static int RzIsRoom302(int stage) { return stage == 1 || stage == 0x0A; }
static int RzIsConsumable(int item) { return item >= 1 && item <= 0x0B && item != 6 && item != 7; }
// Henry's usable weapons: 0x10 .. 0x35 without the broken golf clubs (0x16 .. 0x2C even) and the Broken Wine Bottle
// 0x2E (Eileen's 0x80 .. 0x84: weights_sim.h WtIsHers; v3.105.0 EILEEN WPN: their own part of the plan, RzPlanHers)
static int RzIsHenryWeapon(int item)
{
    if (item < 0x10 || item > 0x35 || item == 0x2E) return 0;
    return !(item >= 0x16 && item <= 0x2C && !(item & 1));
}
static const char *RzItemName(int item)  // as drops.inc DropItemName; + the weapons (the cheat table's item list)
{
    static const char *const kW[0x26] = { "Pistol", "Richard's Revolver", "Steel Pipe", "Paper-Cutting Knife", "Aluminium Bat",
                                          "Driver", "Broken Driver", "3-Wood", "Broken 3-Wood", "3-Iron", "Broken 3-Iron",
                                          "4-Iron", "Broken 4-Iron", "5-Iron", "Broken 5-Iron", "6-Iron", "Broken 6-Iron",
                                          "7-Iron", "Broken 7-Iron", "8-Iron", "Broken 8-Iron", "9-Iron", "Broken 9-Iron",
                                          "Pitching Wedge", "Broken Pitching Wedge", "Sand Wedge", "Broken Sand Wedge",
                                          "Putter", "Broken Putter", "Wine Bottle", "Broken Wine Bottle", "Spade",
                                          "Rusty Axe", "Pickaxe of Despair", "Stun Gun", "Bug Spray", "Torch", "Chainsaw" };
    switch (item) {
    case 0x01: return "Pistol Bullets";
    case 0x02: return "Revolver Bullets";
    case 0x03: return "Silver Bullets";
    case 0x04: return "Holy Candle";
    case 0x05: return "Sword of Obedience";
    case 0x08: return "Saint Medallion";
    case 0x09: return "Nutrition Drink";
    case 0x0A: return "Ampoule";
    case 0x0B: return "Portable Medical Kit";
    }
    if (WtIsHers(item)) {  // v3.105.0 EILEEN WPN (items_table.inc's names)
        static const char *const kE[WT_N_HERS] = { "Eileen's Bag", "Submachine Gun", "Nightstick", "Riding Crop", "Chain" };
        return kE[item - 0x80];
    }
    return item >= 0x10 && item <= 0x35 ? kW[item - 0x10] : "?";
}
// the plain-pickup rule (tools/rz_scan.py is_plain): kind 4 with the stock event-object functions, no event record of its
// own, no model / texture override, exactly one item word, an item 1..0x0B but not 6 / 7 (no model, no pickup script)
static int RzIsPlain(int kind, int funcsSet, unsigned record, unsigned model, unsigned tex, int itemWrites, unsigned item)
{
    return kind == 4 && !funcsSet && !record && !model && !tex && itemWrites == 1 && RzIsConsumable((int)item);
}
// (v3.65 RZ365B: RzInPool moved to the plans below: it reads the plan's input now)
// Random's consumable draw: Supply Drops' three groups and their item weights (drops.inc kDropCommon / kDropUncommon /
// kDropRare, v3.38 DR338c: common Drink / Pistol / Revolver 1 : 1 : 1, uncommon Kit 2 : Candle 1, rare Medallion / Ampoule /
// Silver / Sword 1 each; test/rando_sim_test.c compares them with drops.inc), the groups weighted as the stock pool mixes
// them (91 common, 28 uncommon, 18 rare of 137). Keep Specials On leaves out Candle, Medallion and Sword.
typedef struct { unsigned char item, weight; } RzItemW;
static const RzItemW kRzCommon[3] = { { 0x09, 1 }, { 0x01, 1 }, { 0x02, 1 } };
static const RzItemW kRzUncommon[2] = { { 0x0B, 2 }, { 0x04, 1 } };
static const RzItemW kRzRare[4] = { { 0x08, 1 }, { 0x0A, 1 }, { 0x03, 1 }, { 0x05, 1 } };
static const int kRzGroupW[3] = { 91, 28, 18 };
// round 2: the weapons group. A plain spot draws a weapon 6 times in 143 (about 4 %: some 5-6 over the game's 137), a
// weapon spot every other time (its other half the consumable mix): each weapon of the allowed ones alike.
#define RZ_W_PLAIN 6
#define RZ_W_WSPOT 137
static int RzPickW(const RzItemW *t, int n, unsigned h, int keep)
{
    int i, total = 0, x;
    for (i = 0; i < n; ++i)
        if (!(keep && RzIsSpecial(t[i].item))) total += t[i].weight;
    if (total <= 0) return 0;
    x = (int)(h % (unsigned)total);
    for (i = 0; i < n; ++i) {
        if (keep && RzIsSpecial(t[i].item)) continue;
        if (x < t[i].weight) return t[i].item;
        x -= t[i].weight;
    }
    return 0;
}
static int RzRandomItem(unsigned key, int keep)  // a consumable (v1's draw: the same key gives v1's item)
{
    const unsigned g = RzHash4(key, 0x47525055u, 0, 0) % (unsigned)(kRzGroupW[0] + kRzGroupW[1] + kRzGroupW[2]);
    const unsigned h = RzHash4(key, 0x4954454Du, 1, 0);
    if (g < (unsigned)kRzGroupW[0]) return RzPickW(kRzCommon, 3, h, keep);
    if (g < (unsigned)(kRzGroupW[0] + kRzGroupW[1])) return RzPickW(kRzUncommon, 2, h, keep);
    return RzPickW(kRzRare, 4, h, keep);
}
// a slot's key: the seed, the stage, the room and its taken bit (the slot the save knows; both halves share it)
static unsigned RzSlotKey(unsigned seed, int stage, int room, int taken)
{
    return RzHash4(seed, (unsigned)stage, (unsigned)room, 0x534C0000u ^ (unsigned)(taken & 0xFFFF));
}
// round 2 (Change Each Visit): the key of a slot at the room's k-th visit (k = 0: v1's key)
static unsigned RzVisitKey(unsigned slotKey, unsigned k) { return k ? RzHash4(slotKey, k, 0x56495354u, 0) : slotKey; }

// ---------------------------------------------------------------- memory window, scripts, records, item tables
// [lo, hi) of memory at base (the game: .data from the pickup records to the end of the room scripts at their own
// address; the test: the exe's bytes)
typedef struct { const unsigned char *base; unsigned lo, hi; } RzWin;
#define RZ_DATA_LO 0x00618000u    // the pickup scripts / records (0x618C60..), the item tables 0x62D5E0 / 0x62DD18
#define RZ_SCRIPT_LO 0x0065540Cu  // the room scripts' object (data_map: 0x0065540C .. 0x00694B78)
#define RZ_SCRIPT_HI 0x00694B78u
// v3.110.0 EDITOR E1: a pack's list may have changed an enemy's or a pickup's word (places.inc PlcWas): the scans read the game's own
// number there, so a world is still known as the stock one. NULL = no pack
static int (*g_rzWas)(unsigned va, unsigned *v);
static int RzRd(const RzWin *w, unsigned va, unsigned *out)
{
    if (va < w->lo || va > w->hi - 4u || (va & 3u)) return 0;
    if (g_rzWas && va >= RZ_SCRIPT_LO && g_rzWas(va, out)) return 1;
    memcpy(out, w->base + (va - w->lo), 4);
    return 1;
}
// a pickup message script of the stock shape giving `item` (see the facts above)
static int RzStdScript(const RzWin *w, unsigned p, int item)
{
    static const unsigned kShape[15] = { 0xFFFF0401u, 1, 0xFFFF0102u, 0, 0xFFFF0404u, 0x50ABE0u, 0xFFFF0201u, 0xFFFF0302u,
                                         0xFFFF0202u, 0xFFFF0301u, 0xFFFF0101u, 0, 0xFFFF0403u, 0, 0xFFFF0301u };
    unsigned v;
    int i;
    for (i = 0; i < 15; ++i) {
        if (!RzRd(w, p + 4u * (unsigned)i, &v)) return 0;
        if (i == 13 ? v != (unsigned)item : (i != 3 && i != 11 && v != kShape[i])) return 0;
    }
    return 1;
}
// an event record that adds nothing to the default record 0x6184E4 but its script: key 0, no condition, init 0x4CD5D0
// (RUN_MSG args[0]), update 0x4CD680, no late / finish / files, args[1..3] 0, args[0] a stock-shaped script giving item
static int RzSimpleRecord(const RzWin *w, unsigned rec, int item)
{
    static const unsigned kRec[11] = { 0, 0, 0x4CD5D0u, 0x4CD680u, 0, 0, 0, 0, 0, 0, 0 };
    unsigned v[11];
    int i;
    for (i = 0; i < 11; ++i) {
        if (!RzRd(w, rec + 4u * (unsigned)i, &v[i])) return 0;
        if (i != 7 && v[i] != kRec[i]) return 0;
    }
    return RzStdScript(w, v[7], item);
}
// ItemGetPickupScript's table 0x62DD18 (40 x {script, item}): the item has a stock-shaped default script
static int RzDefaultScript(const RzWin *w, int item)
{
    unsigned s, it;
    int i;
    for (i = 0; i < 40; ++i)
        if (RzRd(w, 0x62DD18u + 8u * (unsigned)i + 4u, &it) && it == (unsigned)item)
            return RzRd(w, 0x62DD18u + 8u * (unsigned)i, &s) && RzStdScript(w, s, item);
    return 0;
}
// ItemGetModelFile's table 0x62D5E0 (153 x {model, texture, item}): the file of the item's model (-1 = none)
static int RzModelFile(const RzWin *w, int item)
{
    unsigned m, it;
    int i;
    for (i = 0; i < 153; ++i)
        if (RzRd(w, 0x62D5E0u + 12u * (unsigned)i + 8u, &it) && it == (unsigned)item)
            return RzRd(w, 0x62D5E0u + 12u * (unsigned)i, &m) ? (int)(m & 0xFFFu) : -1;
    return -1;
}
// v3.67 WP367 (staging\v367_weapons\RESEARCH.md sections 1 and 5, step 1): Refined's ItemGetPickupScript hook
// (pickscript.inc, JMP at 0x4F4790) answers ONLY ids the table 0x62DD18 lacks, for five weapons, with their own stock
// bank-1 pickup scripts (the scripts of their 2:1 Subway / 5:13 / 5:14 / 3:11 spots); every other id runs the stock code.
// Each pair is used only when RzHookScriptOk holds on the image (the running exe's .data, or the stock exe in the test):
// the table has no row for the item and the script is stock-shaped and gives it (RzStdScript). Any mismatch: that id
// stays unanswered (no hook entry: today's greys).
typedef struct { unsigned char item; unsigned script; } RzHookScript;
#define RZ_HOOK_N 5
static const RzHookScript kRzHookScripts[RZ_HOOK_N] = {
    { 0x11, 0x619868u },  // Richard's Revolver: "This is the gun Richard was using..." (1:2B / 1:2C)
    { 0x2F, 0x62ACA0u },  // Spade (1:99 / 1:9A)
    { 0x30, 0x62AD10u },  // Rusty Axe (1:9D / 1:9E)
    { 0x31, 0x62AE00u },  // Pickaxe of Despair (1:A1 / 1:A2)
    { 0x35, 0x6197A8u },  // Chainsaw (1:AD / 1:AE)
};
// the table 0x62DD18 has a row for item (ItemScriptFind 0x4F4790's test: the row's item read as a signed 16-bit word)
static int RzTableHasItem(const RzWin *w, int item)
{
    unsigned it;
    int i;
    for (i = 0; i < 40; ++i)
        if (RzRd(w, 0x62DD18u + 8u * (unsigned)i + 4u, &it) && (int)(short)(it & 0xFFFFu) == item) return 1;
    return 0;
}
static int RzHookScriptOk(const RzWin *w, int item, unsigned script)
{
    return item > 0 && item < RZ_ITEM_N && !RzTableHasItem(w, item) && RzStdScript(w, script, item);
}
// the hook's answers: out[item] = the script it returns (0 = not answered: the stock code answers); returns how many
static int RzHookAnswers(const RzWin *w, unsigned *out)
{
    int k, n = 0;
    memset(out, 0, sizeof(unsigned) * RZ_ITEM_N);
    for (k = 0; k < RZ_HOOK_N; ++k)
        if (RzHookScriptOk(w, kRzHookScripts[k].item, kRzHookScripts[k].script)) out[kRzHookScripts[k].item] = kRzHookScripts[k].script, ++n;
    return n;
}
// v3.105.0 EILEEN WPN: hers: the table has no row for any of the five; each has its own stock bank-1 script (checked as the five above)
static const RzHookScript kRzHersScripts[WT_N_HERS] = {
    { 0x80, 0x626700u }, { 0x81, 0x6198A8u }, { 0x82, 0x6197E8u }, { 0x83, 0x6198E8u }, { 0x84, 0x619828u } };
static int RzHersAnswers(const RzWin *w, unsigned *out)  // adds hers to out[RZ_ITEM_N]; returns how many checked out
{
    int k, n = 0;
    for (k = 0; k < WT_N_HERS; ++k)
        if (RzHookScriptOk(w, kRzHersScripts[k].item, kRzHersScripts[k].script)) out[kRzHersScripts[k].item] = kRzHersScripts[k].script, ++n;
    return n;
}
// the answered weapons as bits (item - 0x10), weights_sim.h WtMaskNoScript's input; answers NULL = no hook (0)
static unsigned long long RzHookBits(const unsigned *answers)
{
    unsigned long long b = 0;
    int i;
    for (i = 0x10; answers && i < RZ_ITEM_N; ++i)
        if (answers[i] && WtWpnBit(i) >= 0) b |= 1ull << WtWpnBit(i);  // v3.105.0 EILEEN WPN: (the bit's one rule)
    return b;
}
// the weapons a spot may take: m57 = its model is in wp_model.bin (resident in every world with pickups), def = a
// stock-shaped default script (a spot without a record of its own can take it), rec = a simple record giving it (a
// weapon spot can take it with that record word; 0 = none found)
// v3.67 WP367: + hook = Refined's ItemGetPickupScript hook answers it (RzWeaponsSetHook from the hook's own table): the
// default record runs the hook's script, so a plain spot takes it too. def stays the stock table's (v3.64's meaning: the
// legacy draw replays v3.64 with it, RzWeaponFitsV364; outRec keeps a weapon spot's own simple record where one exists)
// v3.69 P4: + mfile = the model file of the item's pickup (RzModelFile; -1 none: Weapon Limits Off places a weapon whose model is
// not in wp_model.bin when the room load can make that file resident) and script = a pickup script that gives it (the stock
// table's, else the hook's answer; 0 = none: a keyed copy of a record needs one)
typedef struct { unsigned char def[RZ_ITEM_N], m57[RZ_ITEM_N]; unsigned rec[RZ_ITEM_N]; unsigned char hook[RZ_ITEM_N];
                 short mfile[RZ_ITEM_N]; unsigned script[RZ_ITEM_N]; } RzWeapons;
static unsigned RzDefaultScriptVa(const RzWin *w, int item)  // the table's stock-shaped script giving the item, 0 = none
{
    unsigned s, it;
    int i;
    for (i = 0; i < 40; ++i)
        if (RzRd(w, 0x62DD18u + 8u * (unsigned)i + 4u, &it) && it == (unsigned)item)
            return RzRd(w, 0x62DD18u + 8u * (unsigned)i, &s) && RzStdScript(w, s, item) ? s : 0;
    return 0;
}
static void RzWeaponsInit(const RzWin *w, RzWeapons *t)
{
    int i;
    memset(t, 0, sizeof *t);
    for (i = 0; i < RZ_ITEM_N; ++i) t->mfile[i] = -1;
    for (i = 1; i <= 0x0B; ++i)  // v3.105.0 EILEEN WPN: the script word of a record copy at one of her spots
        if (RzIsConsumable(i)) t->script[i] = RzDefaultScriptVa(w, i);
    for (i = 0x10; i <= 0x35; ++i) {
        if (!RzIsHenryWeapon(i)) continue;
        t->m57[i] = RzModelFile(w, i) == 0x57;
        t->mfile[i] = (short)RzModelFile(w, i);
        t->def[i] = (unsigned char)RzDefaultScript(w, i);
        t->script[i] = RzDefaultScriptVa(w, i);
    }
}
// v3.67 WP367: the weapons the installed hook answers (answers[item] != 0: pickscript.inc's g_psScript, the test's
// RzHookAnswers; NULL = no hook: every hook[] 0, the v3.66 table)
static void RzWeaponsSetHook(RzWeapons *t, const unsigned *answers)
{
    int i;
    for (i = 0; i < RZ_ITEM_N; ++i) {
        t->hook[i] = (unsigned char)(answers && RzIsHenryWeapon(i) && answers[i] != 0);
        if (t->hook[i] && !t->script[i]) t->script[i] = answers[i];  // v3.69 P4: the keyed copies' script word
        if (WtIsHers(i)) t->hook[i] = (unsigned char)(answers && answers[i]), t->script[i] = answers ? answers[i] : 0;  // v3.105.0 EILEEN WPN
    }
}
// a weapon may lie at a spot: plain (no record word) needs its default script, a weapon spot a default script or a record
// v3.67 WP367: + the hook's script counts as a default script (the default record asks ItemGetPickupScript)
static int RzWeaponFits(const RzWeapons *t, int item, int weaponSpot)
{
    return RzIsHenryWeapon(item) && t->m57[item] && (t->def[item] || t->hook[item] || (weaponSpot && t->rec[item]));
}
// v3.69 P4 (Weapon Limits): spot = 0 plain, 1 weapon spot (RZK_*), 2 keyed spot. off = 0 is RzWeaponFits exactly (spot 2 never
// fits: keyed spots are not in the Safe pool). Off: the model may also be a known file (the room load makes it resident,
// randomizer.inc RzLoadWeaponFiles) and a keyed spot takes any weapon with a pickup script (the record copy carries it).
static int RzWeaponFitsL(const RzWeapons *t, int item, int spot, int off)
{
    if (spot == 3)  // v3.105.0 EILEEN WPN: one of her spots (RZK_HERS): a record copy with the weapon's own script
        return RzIsHenryWeapon(item) && t->script[item] && (t->m57[item] || (off && t->mfile[item] >= 0));
    if (!off) return spot < 2 && RzWeaponFits(t, item, spot);
    if (!RzIsHenryWeapon(item) || !(t->m57[item] || t->mfile[item] >= 0)) return 0;
    return t->def[item] || t->hook[item] || (spot == 1 && t->rec[item]) || (spot == 2 && t->script[item]);
}
// v3.67 WP367: v3.64's rule (the stock table only), for the legacy draw (RzPickWeapon): its picks stay v3.64's exactly
static int RzWeaponFitsV364(const RzWeapons *t, int item, int weaponSpot)
{
    return RzIsHenryWeapon(item) && t->m57[item] && (t->def[item] || (weaponSpot && t->rec[item]));
}

// ---------------------------------------------------------------- the script scan
#define RZ_VMAX 64    // pickups in the pool of one script (stock: 20 plain + 7 weapon spots at most)
#define RZ_ROOMS 256
#define RZ_GUARD 400000
enum { RZK_PLAIN, RZK_WEAPON, RZK_KEYED, RZK_HERS };  // v3.105.0 EILEEN WPN: + RZK_HERS: a stock spot of one of Eileen's weapons
typedef char RzkHersFits[RZK_HERS == 3 ? 1 : -1];
static int g_rzScanHers;  // v3.105.0 EILEEN WPN: 1 = RzScanRoom also records her spots (nHers); 0 = v3.104.0's scan
// v3.69 P4: RZK_KEYED = a weapon spot with a story key (Weapon Limits Off only)
static int g_rzScanKeyed;  // v3.69 P4: 1 = RzScanRoom also records the keyed spots (after the others in s[], in nKeyed); 0 = the stock scan
// va = the item word; recVa / rec = the record word and its stock value (weapon spots; 0 for plain)
// v3.110.0 EDITOR E1: held (randomizer.inc RzHeldMarks, before each plan): RZ_HELD_ITEM = a pack chose its item: out of the draw;
// RZ_HELD_ANY = a pack holds any number of it: nothing promised lies there
enum { RZ_HELD_ITEM = 1, RZ_HELD_ANY = 2 };
typedef struct { unsigned va, recVa, rec; unsigned short room, n, taken; unsigned char item, kind, held; } RzSlot;
typedef struct {
    int n, nPlain, nWeapon, nKeyed, overflow, kind4, rooms, bad;  // bad: a read outside the window, a room >= 256, the guard
    unsigned roomStart[RZ_ROOMS];         // gRoomScripts' value for the room (0 = none): the word after its tag 0
    RzSlot s[RZ_VMAX];
    int nHers;  // v3.105.0 EILEEN WPN
} RzScan;
typedef struct {
    int kind, funcs, writes, recWrites, rec20;
    unsigned item, itemVa, model, tex, record, recVa, taken;
} RzObj;
// v3.69 P4: a pickup script that gives item (any bank: the Pistol's bank 4, the Torch's bank 6): a GIVE (0xFFFF0403) of the
// item before the script's END (0xFFFF0001), within 40 words
static int RzGivesScript(const RzWin *w, unsigned p, int item)
{
    unsigned v, a;
    int i;
    for (i = 0; i < 40; ++i) {
        if (!RzRd(w, p + 4u * (unsigned)i, &v)) return 0;
        if (v == 0xFFFF0001u) return 0;
        if (v == 0xFFFF0403u) return RzRd(w, p + 4u * (unsigned)i + 4u, &a) && a == (unsigned)item;
    }
    return 0;
}
// v3.69 P4: a keyed weapon record: the stock functions (init 0x4CD5D0 RUN_MSG, update 0x4CD680), nothing else but a key, a
// condition and the script word (7) that gives the item; never the New Game+ Chainsaw's (its condition 0x4E0B70 reads the
// Chainsaw itself)
static int RzKeyedRecord(const RzWin *w, unsigned rec, int item)
{
    unsigned v[11];
    int i;
    for (i = 0; i < 11; ++i)
        if (!RzRd(w, rec + 4u * (unsigned)i, &v[i])) return 0;
    if (v[2] != 0x4CD5D0u || v[3] != 0x4CD680u || v[4] || v[5] || v[6] || v[8] || v[9] || v[10] || v[1] == 0x4E0B70u) return 0;
    return RzGivesScript(w, v[7], item);
}
// v3.105.0 EILEEN WPN: a record of one of her stock spots: the stock functions, a key or none, no condition or the gun's (0x4E6D00: a best
// score of 90), and her stock-shaped script. The chain's spot has no item word (its look is an object of its own, 0x4E0A40): never one.
#define RZ_HERS_COND 0x4E6D00u
static int RzHersRecord(const RzWin *w, unsigned rec, int item)
{
    unsigned v[11];
    int i;
    for (i = 0; i < 11; ++i)
        if (!RzRd(w, rec + 4u * (unsigned)i, &v[i])) return 0;
    if (v[2] != 0x4CD5D0u || v[3] != 0x4CD680u || v[4] || v[5] || v[6] || v[8] || v[9] || v[10] || (v[1] && v[1] != RZ_HERS_COND)) return 0;
    return WtIsHers(item) && RzStdScript(w, v[7], item);
}
// the copy the randomizer lays there: the key and the functions stay, the script word is the item's; no condition (with it the thing
// would stay hidden without the score)
static void RzHersCopyWords(const unsigned *stock, unsigned script, unsigned *out)
{
    int i;
    for (i = 0; i < 11; ++i) out[i] = stock[i];
    out[1] = 0, out[7] = script;
}
// her models: eil_arms.bin (file 0x5A) holds all five and is resident in every world while Playable Eileen is on; the item table 0x62D5E0
// names it for the gun and the crop only. The other three rows as they are in the stock exe and as ours. 0 = not one row of the item with
// exactly these two words (then the rows are left alone)
#define RZ_HERS_FILE 0xF000F05Au
#define RZ_HERS_PROBE 0xF006F05Au
#define RZ_HERS_ROWS 3
typedef struct { unsigned char item; unsigned model, tex, newModel, newTex; } RzHersRow;
static const RzHersRow kRzHersRows[RZ_HERS_ROWS] = {
    { 0x80, 0xF002F144u, 0xF003F144u, 0xF006F05Au, 0xF001F05Au },
    { 0x82, 0xF006F19Au, 0xF007F19Au, 0xF009F05Au, 0xF004F05Au },
    { 0x84, 0xF00BF0B6u, 0xF002F0B6u, 0xF008F05Au, 0xF003F05Au } };
static unsigned RzHersRowVa(const RzWin *w, int item, unsigned model, unsigned tex)
{
    unsigned va = 0, m, t, it;
    int i, n = 0;
    for (i = 0; i < 153; ++i) {
        const unsigned p = 0x62D5E0u + 12u * (unsigned)i;
        if (!RzRd(w, p + 8u, &it) || it != (unsigned)item) continue;
        ++n;
        if (RzRd(w, p, &m) && RzRd(w, p + 4u, &t) && m == model && t == tex) va = p;
    }
    return n == 1 ? va : 0;
}
// the chain's own spot (3:23): its question's record has no condition, for the stock game knows one chain only; found elsewhere, the spot would
// go on asking although nothing hangs there. The game's own test "never taken" (0x4E0A20: the glow at that place uses it) goes into the
// condition word: in the stock game that changes nothing. Returns the word's address when the record is the stock one with `now` in it, else 0
#define RZ_CHAIN_REC 0x6225D8u
#define RZ_CHAIN_COND 0x4E0A20u
#define RZ_CHAIN_CODE 0x00008468u  // its first four bytes: push 84h
static unsigned RzChainCondVa(const RzWin *w, unsigned now)
{
    unsigned v[11];
    int i;
    for (i = 0; i < 11; ++i)
        if (!RzRd(w, RZ_CHAIN_REC + 4u * (unsigned)i, &v[i])) return 0;
    if (v[0] || v[1] != now || v[2] != 0x4CD5D0u || v[3] != 0x4CD680u || v[4] || v[5] || v[6] || v[7] != 0x619828u || v[8] || v[9] || v[10]) return 0;
    return RZ_CHAIN_REC + 4u;
}
// the keyed copy of a record: the stock words with the script word (7) replaced (key, condition, functions kept: the story
// key still fires). out[11].
static void RzKeyedCopyWords(const unsigned *stock, unsigned script, unsigned *out)
{
    int i;
    for (i = 0; i < 11; ++i) out[i] = stock[i];
    out[7] = script;
}
// v3.69 fix 2 (WL-P2-001 / audit R1): the keyed copies' table, one entry per (stock record, script) pair ever asked for in the session, append only
// and never freed (a room record may point at a copy for the whole session). Sized for every keyed spot x every weapon with room to spare:
// 26 keyed slots (13 distinct records) x 16 weapons = 416 at most; RZ_KCP_N 512. A full table refuses (logged), never overwrites.
#define RZ_KCP_N 512
typedef struct { unsigned stock, script, w[11]; } RzKeyedCp;
static int RzKcpFind(const RzKeyedCp *t, int n, unsigned stock, unsigned script)  // the entry, -1 = none
{
    int i;
    for (i = 0; i < n; ++i)
        if (t[i].stock == stock && t[i].script == script) return i;
    return -1;
}
// the bathroom's steel pipe: stage 1 (Room 302) room 3, the record 0x61AFD0 (story key 6)
#define RZ_BATH_STAGE 1
#define RZ_BATH_ROOM 3
#define RZ_BATH_REC 0x61AFD0u
static int RzIsBathSlot(int stage, const RzSlot *s) { return stage == RZ_BATH_STAGE && s->kind == RZK_KEYED && s->room == RZ_BATH_ROOM && s->rec == RZ_BATH_REC; }
// v3.69 fix 1 (WL-001): the bathroom's weapon is reserved for Room 302's own slots (stage 1: every room of the apartment, the bathroom's
// included) only: the reservation is applied to no slot of another stage
static int RzReserveCovers(int stage, const RzSlot *s) { (void)s; return stage == RZ_BATH_STAGE; }
static void RzObjFlush(const RzWin *w, const RzObj *o, int room, int n, RzScan *out)
{
    int kind = -1;
    if (o->kind == 4) ++out->kind4;
    if (RzIsPlain(o->kind, o->funcs, o->record, o->model, o->tex, o->writes, o->item)) kind = RZK_PLAIN;
    // round 2: a weapon spot: kind 4, stock functions, no model / texture override, one item word, one record word (tag
    // 0x18, not 0x20), one of Henry's weapons in wp_model.bin, its record simple (it gives that weapon)
    else if (o->kind == 4 && !o->funcs && !o->model && !o->tex && o->writes == 1 && o->recWrites == 1 && !o->rec20 &&
             RzIsHenryWeapon((int)o->item) && RzModelFile(w, (int)o->item) == 0x57 && RzSimpleRecord(w, o->record, (int)o->item))
        kind = RZK_WEAPON;
    else if (g_rzScanKeyed && o->kind == 4 && !o->funcs && !o->model && !o->tex && o->writes == 1 && o->recWrites == 1 && !o->rec20 &&
             RzIsHenryWeapon((int)o->item) && RzKeyedRecord(w, o->record, (int)o->item))
        kind = RZK_KEYED;  // v3.69 P4
    else if (g_rzScanHers && o->kind == 4 && !o->funcs && !o->model && !o->tex && o->writes == 1 && o->recWrites == 1 && !o->rec20 &&
             RzHersRecord(w, o->record, (int)o->item))
        kind = RZK_HERS;  // v3.105.0 EILEEN WPN
    if (kind < 0) return;
    if (out->n >= RZ_VMAX) {
        out->overflow = 1;
        return;
    }
    {
        RzSlot *s = &out->s[out->n++];
        s->va = o->itemVa, s->room = (unsigned short)room, s->n = (unsigned short)n, s->taken = (unsigned short)o->taken;
        s->item = (unsigned char)o->item, s->kind = (unsigned char)kind;
        s->recVa = kind != RZK_PLAIN ? o->recVa : 0, s->rec = kind != RZK_PLAIN ? o->record : 0;
        if (kind == RZK_HERS) ++out->nHers;  // v3.105.0 EILEEN WPN
        else if (kind == RZK_KEYED) ++out->nKeyed;
        else if (kind == RZK_WEAPON) ++out->nWeapon;
        else ++out->nPlain;
    }
}
// one room: the runner's rule from the room's start (gRoomScripts[room])
static void RzScanRoom(const RzWin *w, unsigned p, int room, RzScan *out)
{
    unsigned wd, a;
    int first = 1, guard = 0, n = 0;
    RzObj o;
    memset(&o, 0, sizeof o);
    for (;;) {
        unsigned tag, num;
        if (++guard > RZ_GUARD || !RzRd(w, p, &wd)) {
            out->bad = 1;
            return;
        }
        tag = wd & 0xFFFFu, num = wd >> 16;
        if (!first && (wd == 0xF0F0F0F0u || tag == 0)) break;
        if (tag == 1 && !first) {
            RzObjFlush(w, &o, room, n, out);
            ++n;
            memset(&o, 0, sizeof o);
        }
        switch (tag) {
        case 1: if (num >= 1 && RzRd(w, p + 4, &a)) o.kind = (int)a; break;
        case 2: case 3: case 4: case 5: case 6: case 7: o.funcs = 1; break;
        case 0x0A:
            if (num >= 4) {
                if (!RzRd(w, p + 4, &o.model) || !RzRd(w, p + 8, &o.tex) || !RzRd(w, p + 12, &o.item)) { out->bad = 1; return; }
                o.itemVa = p + 12, ++o.writes;
            }
            break;
        case 0x0B: case 0x0D: case 0x24: if (num >= 1 && !RzRd(w, p + 4, &o.model)) { out->bad = 1; return; } break;
        case 0x0C: case 0x0E: if (num >= 1 && !RzRd(w, p + 4, &o.tex)) { out->bad = 1; return; } break;
        case 0x0F: case 0x29:
            if (num >= 1) {
                if (!RzRd(w, p + 4, &o.item)) { out->bad = 1; return; }
                o.itemVa = p + 4, ++o.writes;
            }
            break;
        case 0x18:
            if (num >= 1) {
                if (!RzRd(w, p + 4, &o.record)) { out->bad = 1; return; }
                o.recVa = p + 4, ++o.recWrites;
            }
            break;
        case 0x20: if (num >= 1 && !RzRd(w, p + 4, &o.record)) { out->bad = 1; return; } o.rec20 = 1; break;
        case 0x1B: case 0x25: if (num >= 1 && RzRd(w, p + 4, &a)) o.taken = a & 0xFFFFu; break;
        }
        first = 0;
        p += 4u * (num + 1u);
    }
    RzObjFlush(w, &o, room, n, out);
}
// a stage's script from its start (0x6553A4[stage] / 0x6553D8[stage]): 0x52C4C0's room list, then every room. 1 = read
static int RzScanScript(const RzWin *w, unsigned script, RzScan *out)
{
    unsigned p = script, wd, room;
    int guard = 0, r;
    memset(out, 0, sizeof *out);
    for (;;) {
        if (++guard > RZ_GUARD || !RzRd(w, p, &wd)) return out->bad = 1, 0;
        if (wd == 0xF0F0F0F0u) break;
        if ((wd & 0xFFFFu) == 0) {
            if (!RzRd(w, p + 4, &room) || room >= RZ_ROOMS) return out->bad = 1, 0;
            if (!out->roomStart[room]) ++out->rooms;
            out->roomStart[room] = p + 8;  // (a room listed twice: the last one wins, as in 0x52C4C0)
        }
        p += 4u * ((wd >> 16) + 1u);
    }
    for (r = 0; r < RZ_ROOMS; ++r)
        if (out->roomStart[r]) RzScanRoom(w, out->roomStart[r], r, out);
    return !out->bad;
}
// round 2: the simple records the weapon spots of a scan carry (the first one of each weapon)
static void RzWeaponsAdd(RzWeapons *t, const RzScan *sc)
{
    int i;
    for (i = 0; i < sc->n; ++i)
        if (sc->s[i].kind == RZK_WEAPON && sc->s[i].item < RZ_ITEM_N && !t->rec[sc->s[i].item]) t->rec[sc->s[i].item] = sc->s[i].rec;
}

// ---------------------------------------------------------------- the stock tables (tools/rz_scan.py --header)
// cnt[i] = plain pickups of item i + 1; wn = weapon spots
typedef struct { int stage, visit; unsigned script; int n, wn; unsigned char cnt[11]; } RzVisitCount;
// stock exe md5 15a85581eca3d0664089c440b0acada1: per world visit (stage, visit; visit 1 only where the second half has
// its own script)
static const RzVisitCount kRzStock[] = {
    { 0x0, 0, 0x00655420,   0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 0x1, 0, 0x0065A930,   9, 0, { 6, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1 } },
    { 0x1, 1, 0x0065D214,   9, 0, { 6, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1 } },
    { 0x2, 0, 0x0067EF60,   5, 7, { 4, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 } },
    { 0x2, 1, 0x00683AA0,  18, 7, { 5, 0, 1, 3, 1, 0, 0, 1, 6, 0, 1 } },
    { 0x3, 0, 0x00667D30,   3, 1, { 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1 } },
    { 0x3, 1, 0x0066C558,  17, 1, { 2, 1, 1, 3, 0, 0, 0, 1, 8, 0, 1 } },
    { 0x4, 0, 0x006888C0,   3, 0, { 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0 } },
    { 0x4, 1, 0x0068E578,  16, 0, { 6, 0, 0, 3, 0, 0, 0, 2, 4, 0, 1 } },
    { 0x5, 0, 0x0065FCC0,   4, 3, { 2, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0 } },
    { 0x5, 1, 0x006632C8,  20, 5, { 4, 2, 0, 4, 1, 0, 0, 1, 6, 0, 2 } },
    { 0x6, 0, 0x00672090,   3, 1, { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 } },
    { 0x7, 0, 0x006763E0,  10, 1, { 2, 1, 0, 1, 0, 0, 0, 1, 3, 1, 1 } },
    { 0x8, 0, 0x00679FF0,  20, 1, { 4, 1, 0, 2, 1, 0, 0, 1, 8, 1, 2 } },
    { 0x9, 0, 0x00679DB0,   0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 0xA, 0, 0x00688410,   0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { 0xB, 0, 0x0067E270,   0, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
};
#define RZ_STOCK_N ((int)(sizeof kRzStock / sizeof kRzStock[0]))
#define RZ_STOCK_TOTAL 137
#define RZ_STOCK_WEAPON 27
#define RZ_STAGES 13
// 1 = the scan of (stage, visit) gives the stock counts (and the stock script start); 0 = not; -1 = not in the table
static int RzStockMatch(int stage, int visit, unsigned script, const RzScan *sc)
{
    int i, k;
    for (i = 0; i < RZ_STOCK_N; ++i) {
        const RzVisitCount *v = &kRzStock[i];
        unsigned char c[11];
        if (v->stage != stage || v->visit != visit) continue;
        if (v->script != script || sc->bad || sc->overflow || sc->nPlain != v->n || sc->nWeapon != v->wn) return 0;
        memset(c, 0, sizeof c);
        for (k = 0; k < sc->n; ++k)
            if (sc->s[k].kind == RZK_PLAIN && sc->s[k].item >= 1 && sc->s[k].item <= 11) ++c[sc->s[k].item - 1];
        return memcmp(c, v->cnt, sizeof c) == 0;
    }
    return -1;
}

// ---------------------------------------------------------------- the plans
// v3.65 RZ365B (DESIGN.md r4 section 3, Item Types): both Items modes draw by the user's Item Types weights (34 entries,
// weights_sim.h kWtItems): Same World among the stage's own stock set, All Worlds among every entry. Shuffle (v3.48's
// swap of a world's items) and Keep Specials are gone. The one exact replay of v3.64 is the legacy draw: Item Types
// exactly L_items, All Worlds, no reroll scaling, weapons not out (WtLegacyItems, W-R's WTP_LEGACY): then v3.64's Random
// loop runs verbatim (RzPlanLegacy). Everything else is the weighted draw (RzPlanWeighted): per pooled slot the effective
// (rerolled) shares e restricted to E (the stage's eligible entries) and to what fits this slot, WtPick on the slot's key.
// the Items modes the plan reads (W-R's RZI_OFF / RZI_WORLD / RZI_ALL; v3.64's Off / Shuffle / Random: the same numbers)
#define RZP_WORLD 1           // Same World
#define RZP_ALL WT_RZI_ALL    // All Worlds (2)
typedef char RzpModesFit[RZI_OFF == 0 && RZI_N == 3 && RZP_ALL == 2 ? 1 : -1];
// the Subway's one-choice row (0x4F7C00, room_4f76b0.c:283-305, called on entering 2:1 by 0x4FA810): stage 2 room 1, the
// taken bits 11..21. Game mode 0 marks them all taken (0x4F7A90); mode 1: take one and all go; mode 2 (All Weapons):
// ordinary pickups, all 11 there (v3.65 FIX1 R1: kept out of the pool in modes 1 and 2)
#define RZ_ONE_STAGE 2
#define RZ_ONE_ROOM 1
#define RZ_ONE_BIT0 11
#define RZ_ONE_BIT1 21
#define RZ_SPOT_SHARE_DEFAULT 50u  // hidden [Randomizer] WeaponSpotShare (Q4: a weapon spot keeps a weapon about half the time)
// By Room's shares of one room (the caller's WtPlanShares with the room's reroll key): 1 = out[WT_N_ITEMS] holds the shares,
// 0 = nothing eligible is on (WTP_EMPTY: the room's pooled slots keep their items)
typedef int (*RzRoomSharesFn)(void *ctx, int stage, int room, unsigned *out);
typedef struct {
    int mode;                       // the stage's Items mode (RzStageMode): RZI_OFF / RZP_WORLD / RZP_ALL
    unsigned seed;
    const unsigned *roomSalt;       // the room's visit number by room (NULL = 0: fixed); v3.48 fix1 RZ-003: 32 bit
    unsigned roomAll;               // v3.56 RI356: with roomSalt NULL: every room's visit number (By World: the world visit)
    unsigned long long owned;       // bit (item - 0x10): the weapon was obtained (never drawn: it would not show)
    const RzWeapons *wt;            // NULL = no weapons (the weapon spots keep their weapon)
    const unsigned char *taken;     // v3.48 fix1 RZ-001: the stage's taken bits (gPickupTaken[stage]: 50 rooms x 8 bytes),
                                    // NULL = none taken
    // v3.65 RZ365B
    WtMask E;                       // the stage's eligible entries (RzItemMaskWhy: never placeable, Same World set, owned,
                                    // One Weapon out); the weighted draw never leaves it
    const unsigned *e;              // the effective (rerolled) shares, WT_N_ITEMS in kWtItems order; NULL = nothing on
    RzRoomSharesFn roomShares;      // By Room with a reroll: each room's own shares (asked once per room); NULL = e everywhere
    void *ctx;                      // its context
    int legacy;                     // WTP_LEGACY (and mode All Worlds): v3.64's Random loop verbatim
    unsigned spotShare;             // WeaponSpotShare: % of weapon-spot draws made among the eligible weapons (0..100)
    int gameMode;                   // 0x13D1AA0: 0 normal, 1 One Weapon, 2 All Weapons (v3.65 FIX1 R1: proven)
    int weaponsOut;                 // RzWeaponsOut(): mode 1 and OneWeaponWeapons Off: no weapon drawn, weapon spots stock
    // v3.69 P4
    int limitsOff;                  // [Randomizer] WeaponLimits Off: keyed spots pooled, every weapon that can be made to work, no legacy draw
    int pipeClear;                  // story flag 0x5EB is clear (the bathroom pipe not taken): its slot is pooled and its weapon reserved
    // v3.105.0 EILEEN WPN (all 0 = hers are out: v3.104.0's plan)
    int hersOn;                     // hers are in the pool: her stock spots too. E's bits 34..38 = to be found now (WtHersMask)
    unsigned hersShare;             // bits 0..4: the player's share is above 0 (0 % = neither drawn nor promised)
    const unsigned *hersE;          // [WT_N_ITEMS]: hers at 34..38 on Henry's scale (WtHersScale); By Room: roomShares fills them
    const struct RzHersForceS *force;  // the hidden test key (NULL = none)
} RzPlanIn;
// v3.48 fix1 RZ-001: the game's taken bit of a slot (PickupTakenIsClear 0x4F3B30: room < 50, bit < 64; outside = taken,
// as the game answers)
#define RZ_TAKEN_ROOMS 50
#define RZ_TAKEN_SLOTS 64
static int RzSlotTaken(const RzPlanIn *in, const RzSlot *s)
{
    if (!in->taken) return 0;
    if (s->room >= RZ_TAKEN_ROOMS || s->taken >= RZ_TAKEN_SLOTS) return 1;
    return (in->taken[s->room * (RZ_TAKEN_SLOTS / 8) + s->taken / 8] >> (s->taken % 8)) & 1;
}
// v3.48 fix1 RZ-003: a visit count that never returns to an earlier value (32 bit, stops at the top)
static unsigned RzVisitNext(unsigned k) { return k == 0xFFFFFFFFu ? k : k + 1; }
// v3.65 RZ365B: + empty (pooled slots that kept their item: nothing eligible fitted), oneChoice (the Subway row kept out in
// game mode 1), spotsStock (weapon spots kept out: One Weapon), spotWpn (weapon-spot draws made among the weapons), drawn[]
// (by kWtItems entry: the pooled slots' draws, the session's histogram); Shuffle's `unplaced` is gone
typedef struct {
    int pooled, changed, weapons, weaponsStock, empty, oneChoice, spotsStock, spotWpn;
    int refill;  // v3.65 FIX1 R1: Room 302's All Weapons refills kept out (game mode 2)
    int cnt[RZ_ITEM_N], stock[RZ_ITEM_N], drawn[WT_N_ITEMS];
    signed char hersSlot[WT_N_HERS], hersHow[WT_N_HERS];  // v3.105.0 EILEEN WPN: where each of hers lies (-1 nowhere) and why (RZH_*)
} RzPlanStat;
static void RzOrder(const RzScan *v, const int *idx, int m, int *ord)  // idx sorted by (room, n): insertion sort
{
    int i, j;
    for (i = 0; i < m; ++i) {
        const int x = idx[i];
        for (j = i; j > 0 && (v->s[ord[j - 1]].room > v->s[x].room ||
                              (v->s[ord[j - 1]].room == v->s[x].room && v->s[ord[j - 1]].n > v->s[x].n)); --j)
            ord[j] = ord[j - 1];
        ord[j] = x;
    }
}
// v3.65 RZ365B: the Subway's one-choice row in game mode 1 (a Drink there would spend the mode's one weapon choice)
// v3.65 FIX1 R1: and in game mode 2, All Weapons (the 11 weapons there are the mode's point: never drawn away). Mode 2 is
// All Weapons [P]: the New Game selector offers it only when the slot's All Weapons byte (+0x25, gSaveAllWeapons 0x13D1A68)
// is set (MenuModeSelectorInit 0x570990 / MenuModeInput 0x5709E0), which SaveRecordEnding 0x56F690 sets when a mode-1 game
// is cleared on Hard; in mode 2 the row is 11 ordinary pickups (room_4f76b0.c:264-302) and Room 302 grants items 14..1A
// (0x4F78A0). Mode 0 marks the row taken (RzSlotTaken keeps it out anyway).
static int RzOneChoiceSlot(int gameMode, int stage, const RzSlot *s)
{
    return (gameMode == 1 || gameMode == 2) && stage == RZ_ONE_STAGE && s->room == RZ_ONE_ROOM && s->taken >= RZ_ONE_BIT0 && s->taken <= RZ_ONE_BIT1;
}
// v3.65 FIX1 R1: Room 302's All Weapons refills. func_004F78A0 (0x4F78A0, every room build: game_4efbc0.c:201) frees
// pickups 1:1 0x14..0x1D while the chest holds < 900 of item 9 and 1:4 0x14..0x1A while it holds < 500 of item 1, in game
// mode 2 only (the other modes mark them taken: RzSlotTaken). A drawn item there would come back at every room build
// (the chest count it waits for never rises): unlimited random items. Kept stock in mode 2 (the stock exe's scan holds
// 1:4 0x14..0x19; test\rando_sim_test.c).
static int RzModeRefillSlot(int gameMode, int stage, const RzSlot *s)
{
    return gameMode == 2 && stage == 1 && s->taken >= 0x14 && ((s->room == 1 && s->taken <= 0x1D) || (s->room == 4 && s->taken <= 0x1A));
}
// v3.65 RZ365B: a slot is in the pool: the stage draws (mode not Off; Room 302 with Include Room Off is Off by RzStageMode),
// never the Subway row in game mode 1 (whatever OneWeaponWeapons says), a weapon spot only with the weapon table and while
// weapons are not out (it keeps its stock weapon and the game's own One Weapon rule: 0x4F7A90 marks the mode's absent
// weapon pickups taken). Consumables always fit (each has a default script and a resident model: fits.py).
static int RzInPool(const RzPlanIn *in, int stage, const RzSlot *s)
{
    if (in->mode == RZI_OFF || RzOneChoiceSlot(in->gameMode, stage, s)) return 0;
    if (s->held & RZ_HELD_ITEM) return 0;  // v3.110.0 EDITOR E1
    if (RzModeRefillSlot(in->gameMode, stage, s)) return 0;  // v3.65 FIX1 R1
    if (s->kind == RZK_KEYED)  // v3.69 P4: Off only; the bathroom's pipe also needs game mode 0 / 2 and the flag clear
        return in->limitsOff && in->wt != NULL && !in->weaponsOut && (!RzIsBathSlot(stage, s) || (in->gameMode != 1 && in->pipeClear));
    if (s->kind == RZK_HERS) return in->hersOn && in->wt != NULL && !in->weaponsOut;  // v3.105.0 EILEEN WPN
    if (s->kind == RZK_WEAPON) return in->wt != NULL && !in->weaponsOut;
    return 1;
}
// v3.65 RZ365B: Item Types' eligible mask and each excluded entry's WTW_* reason (first reason wins): never placeable
// (always), then in a game: One Weapon (weapons out), owned, not in the world's set (worldOn: Same World with a known set).
// The menu (randomizer.inc RzMenuItemMask) and the plan (RzPlanNow) call this one function.
// v3.67 WP367: + pipeOk (story flag 0x5EB set; randomizer.inc RzPipeOk): in a game the Steel Pipe guard comes first
// (WTW_PIPE while the flag is clear); never placeable says why: no pickup text yet (Pistol, Torch: WTW_NO_TEXT), else
// its model loads in few rooms (WTW_NEVER_LOOSE: Steel Pipe, Knife, Stun Gun, Spade)
// v3.69 P4: + off (Weapon Limits Off) and hookBits (the answered weapons, PsHookBits): the Steel Pipe guard and the model reason
// are gone; the no-text reason stays only for a weapon the hook does not answer. off = 0: v3.68's mask bit for bit.
static void RzItemMaskWhyL(WtMask *E, unsigned char *why, int inGame, int worldOn, WtMask world, unsigned long long owned,
                           int weaponsOut, int pipeOk, int off, unsigned long long hookBits)
{
    *E = WT_ALL(WT_N_ITEMS);
    if (why) memset(why, 0, WT_N_MAX);
    WtMaskOut(E, why, WT_N_ITEMS, WT_HERS_MASK, WTW_EILEEN);  // v3.105.0 EILEEN WPN: (WtHersMask puts them in)
    if (inGame) WtMaskOut(E, why, WT_N_ITEMS, WtMaskPipeL(off, pipeOk), WTW_PIPE);  // v3.67 WP367
    WtMaskOut(E, why, WT_N_ITEMS, WtMaskNoTextL(off, hookBits), WTW_NO_TEXT);  // v3.67 WP367
    WtMaskOut(E, why, WT_N_ITEMS, WtMaskNeverPlaceL(off, hookBits), WTW_NEVER_LOOSE);
    if (!inGame) return;
    WtMaskOut(E, why, WT_N_ITEMS, WtMaskOneWeapon(weaponsOut), WTW_ONE_WEAPON);
    WtMaskOut(E, why, WT_N_ITEMS, WtItemMaskOwned(owned), WTW_OWNED);
    if (worldOn) WtMaskOut(E, why, WT_N_ITEMS, ~world & WT_ALL(WT_N_ITEMS), WTW_WORLD);
}
static void RzItemMaskWhy(WtMask *E, unsigned char *why, int inGame, int worldOn, WtMask world, unsigned long long owned,
                          int weaponsOut, int pipeOk)
{
    RzItemMaskWhyL(E, why, inGame, worldOn, world, owned, weaponsOut, pipeOk, 0, 0);
}
// v3.65 RZ365B: Same World's set: the entries of the stock items of a stage's scans (both halves: plain pickups and weapon
// spots; Room 302 its own). 0 = no slot (a stage without pickups: no restriction is shown or needed).
static WtMask RzWorldMaskOf(const RzScan *v0, const RzScan *v1)
{
    unsigned char items[2 * RZ_VMAX];
    int n = 0, v, i;
    for (v = 0; v < 2; ++v) {
        const RzScan *sc = v ? v1 : v0;
        if (!sc || sc->bad) continue;
        for (i = 0; i < sc->n && i < RZ_VMAX; ++i)
            if (sc->s[i].kind != RZK_KEYED && sc->s[i].kind != RZK_HERS) items[n++] = sc->s[i].item;  // v3.69 P4: (a keyed spot is no part of the world's stock set)
    }
    return WtItemMaskOfItems(items, n);
}
static int RzPickWeapon(const RzPlanIn *in, unsigned h, int weaponSpot, unsigned long long used)
{
    int i, n = 0, x;
    if (!in->wt) return 0;
    for (i = 0x10; i <= 0x35; ++i)  // v3.67 WP367: v3.64's fit rule (the legacy draw's only caller: v3.64's picks exactly)
        if (RzWeaponFitsV364(in->wt, i, weaponSpot) && !(in->owned >> (i - 0x10) & 1) && !(used >> (i - 0x10) & 1)) ++n;
    if (!n) return 0;
    x = (int)(h % (unsigned)n);
    for (i = 0x10; i <= 0x35; ++i)
        if (RzWeaponFitsV364(in->wt, i, weaponSpot) && !(in->owned >> (i - 0x10) & 1) && !(used >> (i - 0x10) & 1) && !x--) return i;
    return 0;
}
// a pooled slot's key (v3.64): the seed, the stage, the room, the taken bit, at the room's visit (By Room) / the world visit
// (By World) / 0 (Reroll Off: v1's fixed draw)
static unsigned RzPlanKey(const RzPlanIn *in, int stage, const RzSlot *s)
{
    return RzVisitKey(RzSlotKey(in->seed, stage, s->room, s->taken), in->roomSalt ? in->roomSalt[s->room] : in->roomAll);
}
// v3.65 RZ365B: the legacy draw = v3.64's RZI_RANDOM loop verbatim (rando_sim.h v3.64.0:641-658, keep = 0): the
// 0x57504E21 weapon roll (137 : 6 at a plain spot, 137 : 137 at a weapon spot), RzPickWeapon, else RzRandomItem
static void RzPlanLegacy(const RzPlanIn *in, int stage, const RzScan *v, const int *ord, int m, unsigned char *out)
{
    unsigned long long used = 0;
    int room = -1, i;
    for (i = 0; i < m; ++i) {
        const RzSlot *s = &v->s[ord[i]];
        const unsigned k = RzPlanKey(in, stage, s);
        const int wspot = s->kind == RZK_WEAPON;
        int it = 0;
        if (s->room != room) used = 0, room = s->room;
        // v3.48 fix1 RZ-001: a taken slot is hidden: it keeps its item and neither redraws nor reserves a weapon
        if (RzSlotTaken(in, s)) continue;
        if (in->wt && RzHash4(k, 0x57504E21u, 0, 0) % (unsigned)(137 + (wspot ? RZ_W_WSPOT : RZ_W_PLAIN)) >= 137u)
            it = RzPickWeapon(in, RzHash4(k, 0x57504E22u, 0, 0), wspot, used);  // (0: every allowed weapon owned / used)
        if (!it) it = RzRandomItem(k, 0);
        if (it) out[ord[i]] = (unsigned char)it;
        if (RzIsHenryWeapon(out[ord[i]])) used |= 1ull << (out[ord[i]] - 0x10);
    }
}
// v3.65 RZ365B: one slot's weighted draw. w = the room's shares e on E, minus what does not fit this spot (a weapon:
// RzWeaponFits, not owned, not drawn already in this room). At a weapon spot, with the key's roll under spotShare %, the
// draw is among the eligible weapons only (if any: Q4, a weapon spot stays a weapon about half the time); else among all
// of w. P(entry) = w / sum w (WtPick: the excluded entries' share goes to the others by their own ratios). Returns the
// item, 0 = nothing eligible fits (the slot keeps its stock item).
// v3.79 R5: an owned weapon is out of the draw, except a golf club (WTF_BREAKABLE: it breaks, so owning one does not take it away)
static int RzOwnedBlocks(int item, unsigned long long owned)
{
    const int i = WtItemIndex(item);
    return WtWpnIn(owned, item) && !(i >= 0 && (kWtItems[i].flags & WTF_BREAKABLE));
}
// v3.105.0 EILEEN WPN: the slot's weights over Henry's list (hers stay 0: RzPlanHers draws them), taken out of RzPickEntry unchanged
static int RzSlotWeights(const RzPlanIn *in, const unsigned *e, int wspot, unsigned long long used, unsigned *w, unsigned *ww)
{
    int i, anyW = 0;
    for (i = 0; i < WT_N_ITEMS; ++i) w[i] = ww[i] = 0;
    for (i = 0; i < WT_N_HENRY; ++i) {
        const int item = kWtItems[i].item, weapon = (kWtItems[i].flags & WTF_WEAPON) != 0;
        int ok = e && e[i] && (in->E >> i & 1u);
        if (ok && weapon)
            ok = in->wt && !in->weaponsOut && RzWeaponFitsL(in->wt, item, wspot, in->limitsOff) && !RzOwnedBlocks(item, in->owned) &&
                 !(used >> (item - 0x10) & 1u);
        else if (ok)
            ok = RzIsConsumable(item) && (wspot != RZK_HERS || (in->wt && in->wt->script[item]));
        w[i] = ok ? e[i] : 0;
        ww[i] = weapon ? w[i] : 0;
        anyW |= ww[i] != 0;
    }
    return anyW;
}
static int RzPickEntry(const RzPlanIn *in, const unsigned *e, unsigned k, int wspot, unsigned long long used, int *spotWpn)
{
    unsigned w[WT_N_ITEMS], ww[WT_N_ITEMS];
    int anyW, pick;
    *spotWpn = 0;
    anyW = RzSlotWeights(in, e, wspot, used, w, ww);
    if (wspot == RZK_KEYED) {  // v3.69 fix 2 (audit D1): a keyed spot draws weapons only (a consumable could not be placed there: the stock pipe stays)
        pick = anyW ? WtPick(ww, WT_N_ITEMS, RzHash4(k, 0x57504B31u, 0, 0)) : -1;
        return pick < 0 ? 0 : kWtItems[pick].item;
    }
    if (wspot && anyW && RzHash4(k, 0x57535054u, 0, 0) % 100u < in->spotShare) {  // 'WSPT'
        *spotWpn = 1;
        pick = WtPick(ww, WT_N_ITEMS, RzHash4(k, 0x57504B31u, 0, 0));
    } else {
        pick = WtPick(w, WT_N_ITEMS, RzHash4(k, 0x57504B31u, 0, 0));  // 'WPK1'
    }
    return pick < 0 ? 0 : kWtItems[pick].item;
}
// v3.65 RZ365B: the weighted draw over the slots ord[0..m) (sorted by room): the room's shares asked once per room (By Room
// with a reroll; else in->e), a weapon at most once per room (v3.64's rule), taken slots skipped (RZ-001)
static void RzPlanWeighted(const RzPlanIn *in, int stage, const RzScan *v, const int *ord, int m, unsigned char *out,
                           RzPlanStat *st)
{
    unsigned buf[WT_N_ITEMS];
    const unsigned *e = in->e;
    unsigned long long used = 0, reserve = 0;  // v3.69 P4: reserve = the bathroom's weapon (drawn first: no other Room 302 spot takes it)
    int room = -1, i;
    for (i = 0; i < m; ++i) {
        const RzSlot *s = &v->s[ord[i]];
        const int wspot = s->kind;  // v3.69 P4: RZK_* = the spot class (0 plain, 1 weapon, 2 keyed)
        int it, spotWpn;
        if (s->room != room) {
            used = RzReserveCovers(stage, s) ? reserve : 0, room = s->room;  // v3.69 fix 1 (WL-001): the reservation only inside Room 302
            if (in->roomShares) e = in->roomShares(in->ctx, stage, room, buf) ? buf : NULL;
        }
        if (RzSlotTaken(in, s)) continue;  // v3.48 fix1 RZ-001: (the legacy rule: no draw, no weapon reserved)
        it = RzPickEntry(in, e, RzPlanKey(in, stage, s), wspot, used, &spotWpn);
        st->spotWpn += spotWpn;
        if (!it) {
            ++st->empty;  // nothing eligible fits: the stock item stays (counted)
            continue;
        }
        out[ord[i]] = (unsigned char)it;
        if (RzIsHenryWeapon(it)) used |= 1ull << (it - 0x10);
        if (in->limitsOff && in->pipeClear && RzIsBathSlot(stage, s) && RzIsHenryWeapon(it)) reserve |= 1ull << (it - 0x10);
    }
}
#include "rzhers_sim.h"  // v3.105.0 EILEEN WPN: hers in the plan (RzPlanHers): their homes, the promise, the draw
// out[i] = the item slot i gets (its stock item when it is not changed); outRec[i] = the record word a weapon spot gets
// (its stock record when the item stays; 0 = the default record for a consumable or a weapon with a default script).
// v3.65 RZ365B: legacy (v3.64's Random) or weighted; no Shuffle, no shared halves (`visit` is only the caller's label)
static void RzPlanVisit(const RzPlanIn *in, int stage, int visit, const RzScan *v, unsigned char *out, unsigned char *pool,
                        unsigned *outRec, RzPlanStat *st)
{
    int idx[RZ_VMAX], ord[RZ_VMAX], m = 0, i, k;
    memset(st, 0, sizeof *st);
    for (i = 0; i < WT_N_HERS; ++i) st->hersSlot[i] = -1;  // v3.105.0 EILEEN WPN
    for (i = 0; i < v->n && i < RZ_VMAX; ++i) {
        const RzSlot *s = &v->s[i];
        out[i] = s->item;
        outRec[i] = s->kind == RZK_KEYED || s->kind == RZK_HERS ? 0 : s->rec;  // v3.69 P4: a keyed slot: 0 = its stock record stays, else the script word of its copy
        pool[i] = (unsigned char)RzInPool(in, stage, s);
        if (pool[i]) {
            if (s->kind != RZK_HERS) idx[m++] = i;  // v3.105.0 EILEEN WPN: (her spots after Henry's draws, which stay v3.104.0's)
        } else if (in->mode != RZI_OFF) {
            if (RzOneChoiceSlot(in->gameMode, stage, s)) ++st->oneChoice;
            else if (RzModeRefillSlot(in->gameMode, stage, s)) ++st->refill;  // v3.65 FIX1 R1
            else if (s->kind == RZK_WEAPON && in->weaponsOut) ++st->spotsStock;
        }
    }
    RzOrder(v, idx, m, ord);
    if (in->limitsOff && in->pipeClear)  // v3.69 P4: the bathroom's slot first (its weapon is reserved before any other Room 302 draw)
        for (i = 1; i < m; ++i)
            if (RzIsBathSlot(stage, &v->s[ord[i]])) {
                const int b = ord[i];
                for (k = i; k > 0; --k) ord[k] = ord[k - 1];
                ord[0] = b;
                break;
            }
    if (in->mode == RZP_ALL && in->legacy && !in->limitsOff) RzPlanLegacy(in, stage, v, ord, m, out);
    else if (in->mode == RZP_WORLD || in->mode == RZP_ALL) RzPlanWeighted(in, stage, v, ord, m, out, st);
    if (in->hersOn && in->mode != RZI_OFF && in->wt && !in->weaponsOut) RzPlanHers(in, stage, visit, v, pool, out, st);  // v3.105.0 EILEEN WPN
    for (i = 0; i < v->n && i < RZ_VMAX; ++i) {
        const RzSlot *s = &v->s[i];
        if (s->kind == RZK_HERS && pool[i] && !RzSlotTaken(in, s) &&  // v3.105.0 EILEEN WPN: the copy's script word (0 = its stock record)
            (out[i] != s->item || st->hersSlot[s->item - 0x80] == i))
            outRec[i] = in->wt->script[out[i]];
        if (s->kind == RZK_KEYED && out[i] != s->item)
            outRec[i] = RzIsHenryWeapon(out[i]) && in->wt ? in->wt->script[out[i]] : 0;  // v3.69 P4: the copy's script word
        else if (s->kind == RZK_WEAPON && out[i] != s->item)
            outRec[i] = RzIsHenryWeapon(out[i]) && in->wt && !in->wt->def[out[i]] ? in->wt->rec[out[i]] : 0;
        if (!pool[i]) continue;
        ++st->pooled;
        if (out[i] != s->item) ++st->changed;
        if (out[i] < RZ_ITEM_N) ++st->cnt[out[i]];
        if (s->item < RZ_ITEM_N) ++st->stock[s->item];
        st->weapons += RzIsHenryWeapon(out[i]) || WtIsHers(out[i]);
        st->weaponsStock += RzIsHenryWeapon(s->item) || WtIsHers(s->item);
        if (!RzSlotTaken(in, s) && (k = WtItemIndex(out[i])) >= 0) ++st->drawn[k];
    }
}
static void RzPlanStage(const RzPlanIn *in, int stage, const RzScan *v0, const RzScan *v1, unsigned char *out0, unsigned char *pool0,
                        unsigned *rec0, RzPlanStat *st0, unsigned char *out1, unsigned char *pool1, unsigned *rec1, RzPlanStat *st1)
{
    RzPlanVisit(in, stage, 0, v0, out0, pool0, rec0, st0);
    if (v1) RzPlanVisit(in, stage, 1, v1, out1, pool1, rec1, st1);
}
// patch-and-restore of one word: written only over the stock value, put back only over our own value
typedef struct { unsigned *word; unsigned stock, now; } RzPatchRec;
static int RzPatchOne(RzPatchRec *r)  // 1 = written, 0 = the word does not hold the stock value (another writer): left
{
    if (*(volatile unsigned *)r->word != r->stock) return 0;
    *(volatile unsigned *)r->word = r->now;
    return 1;
}
static int RzRestoreAll(RzPatchRec *r, int n)  // every word back, the last written first (v3.48 fix1 RZ-002: reverse order);
{                                              // returns how many no longer held our value (left as found)
    int i, other = 0;
    for (i = n - 1; i >= 0; --i) {
        if (*(volatile unsigned *)r[i].word == r[i].now) *(volatile unsigned *)r[i].word = r[i].stock;
        else ++other;
    }
    return other;
}
// v3.48 fix1 RZ-002: one list of written words per room-script run, so a run inside a run (a room built while another is
// being built) never loses the outer one's list. Push at RzBeforeScript, pop (restore) at RzAfterScript, which the
// caller runs from a __finally around the stock runner. Deeper than RZ_DEPTH: that run writes nothing.
#define RZ_DEPTH 4
#define RZ_PATCH_MAX (2 * RZ_VMAX)  // an item word and a record word a pickup at most
typedef struct { RzPatchRec rec[RZ_DEPTH][RZ_PATCH_MAX]; int n[RZ_DEPTH]; int depth; } RzPatchStack;
static int RzStackPush(RzPatchStack *s)  // the level of this run (>= RZ_DEPTH: no list, nothing written)
{
    const int d = s->depth++;
    if (d >= 0 && d < RZ_DEPTH) s->n[d] = 0;
    return d;
}
static int RzStackAdd(RzPatchStack *s, int d, unsigned *word, unsigned stock, unsigned now)  // 1 = written
{
    RzPatchRec *r;
    if (d < 0 || d >= RZ_DEPTH || s->n[d] >= RZ_PATCH_MAX) return 0;
    r = &s->rec[d][s->n[d]];
    r->word = word, r->stock = stock, r->now = now;
    if (!RzPatchOne(r)) return 0;
    ++s->n[d];
    return 1;
}
static int RzStackTrim(RzPatchStack *s, int d, int keep)  // level d's words after the first `keep` back (reverse order)
{
    int other;
    if (d < 0 || d >= RZ_DEPTH || s->n[d] <= keep) return 0;
    other = RzRestoreAll(&s->rec[d][keep], s->n[d] - keep);
    s->n[d] = keep;
    return other;
}
static int RzStackPop(RzPatchStack *s, int d)  // level d and every deeper one still open back (the deepest first)
{
    int k, other = 0;
    if (d < 0) d = 0;
    for (k = (s->depth < RZ_DEPTH ? s->depth : RZ_DEPTH) - 1; k >= d; --k) other += RzStackTrim(s, k, 0);
    s->depth = d;
    return other;
}
// v3.69 P4 (W1 section 5 / 6): the two story nets of Weapon Limits Off. A story key's flag is set by taking the stock pickup; when
// a random draw made that weapon yours first, the stock pickup hides and the flag would never be set. Returns bit 0 = set 0x5EB
// (the hole: the bathroom's weapon is yours), bit 1 = set 0x21D (Walter's ambushes: the Torch is yours, in 3:19 second half).
// Only in Off, only a game mode other than 1 for the pipe (One Weapon sets 0x5EB itself, 0x4F7A90).
typedef struct { int gameMode, stage, room, secondHalf, f5E9, f5EB, f20B, f21D, bathItem; unsigned long long owned; } RzNetIn;  // v3.69 fix 2 (WL-P2-002): no `off` any more: the nets run in Safe too
// v3.69 fix 2 (audit D1 / D3): what the bathroom's slot holds from the plan: the planned weapon when the slot is pooled, not taken and the plan
// word is a Henry weapon, else its stock item (the stock pipe)
static int RzBathWeapon(const RzSlot *s, int pooled, int taken, int planned) { return pooled && !taken && RzIsHenryWeapon(planned) ? planned : (int)s->item; }
#define RZ_NET_PIPE 1
#define RZ_NET_TORCH 2
static int RzStoryNetDecide(const RzNetIn *n)
{
    int r = 0;
    if (n->gameMode != 1 && n->f5E9 && !n->f5EB && RzIsHenryWeapon(n->bathItem) && (n->owned >> (n->bathItem - 0x10) & 1u)) r |= RZ_NET_PIPE;
    if (n->stage == 3 && n->secondHalf && n->room == 0x13 && n->f20B && !n->f21D && (n->owned >> (0x34 - 0x10) & 1u)) r |= RZ_NET_TORCH;
    return r;
}
// a Refined pickup script (pickscript.inc): BANK 0; ASK a; CALL_ON_SHOW 0x50ABE0; CASE 0 NEXT; CASE 1 STOP; SAY b; GIVE item; STOP; END
// (the stock shape with the bank 0 and our text ids), 16 words
static void RzRefinedScript(unsigned *o, int ask, int say, int item)
{
    static const unsigned k[16] = { 0xFFFF0401u, 0, 0xFFFF0102u, 0, 0xFFFF0404u, 0x50ABE0u, 0xFFFF0201u, 0xFFFF0302u, 0xFFFF0202u,
                                    0xFFFF0301u, 0xFFFF0101u, 0, 0xFFFF0403u, 0, 0xFFFF0301u, 0xFFFF0001u };
    int i;
    for (i = 0; i < 16; ++i) o[i] = k[i];
    o[3] = (unsigned)ask, o[11] = (unsigned)say, o[13] = (unsigned)item;
}
// the shape check of that script (a window over its own words: the dll's memory is outside RzWin's stock window): bank 0, the
// stock opcodes, the item; 1 = fine
static int RzRefinedScriptOk(const unsigned *p, int item)
{
    unsigned want[16];
    int i;
    RzRefinedScript(want, (int)p[3], (int)p[11], item);
    for (i = 0; i < 16; ++i)
        if (p[i] != want[i]) return 0;
    return 1;
}
// v3.73 P2: the pickup question / "got it" line of a Refined weapon script as offsets in the MSG_V66 block (pickscript.inc: the
// Pistol's 120 / 121 inside P4's block 116 .. 121, the Torch's 133 / 134, free ids of X-PK's reserved run); item 0x10 / 0x34
static int RzWlPickK(int item, int say) { return item == 0x34 ? 133 + (say != 0) : 120 + (say != 0); }
// message bytes (sh4windowmod.c Encode's byte mode, discard_sim.h DcAskBytes): 00 80, the characters (space 0, else 0x100 - c),
// then FFF7 (the Yes / No page, default Yes) when yn, then FFFF. Returns the bytes written, 0 = does not fit
static int RzMsgBytes(unsigned char *out, int n, const char *s, int yn)
{
    int k = 0, len = 0;
    while (s && s[len]) ++len;
    if (!out || n < 2 + len + 4) return 0;
    out[k++] = 0x00, out[k++] = 0x80;
    for (; *s; ++s) out[k++] = *s == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)*s);
    if (yn) out[k++] = 0xFF, out[k++] = 0xF7;
    out[k++] = 0xFF, out[k++] = 0xFF;
    return k;
}
// v3.102.0 REV: the Revolver's pickup lines before Richard's death (flag 0x38F clear). The stock script 0x619868 asks
// message 1:2B (two pages: a line, then the Yes / No question) and says 1:2C; the game's own line again once he is dead.
// -1 = the stock line; 0 = our 1:2B, 1 = our 1:2C. English only (language 1, message_item_msg_b.bin)
#define RZ_REV_N 2
static int RzRevLine(int bank, int id, int lang, int flag38F)
{
    if (bank != 1 || lang != 1 || flag38F) return -1;
    return id == 0x2B ? 0 : id == 0x2C ? 1 : -1;
}
// one page at out + k: 00 80, the text ('{' = the item-name colour FF 01, '}' = FF 00), end = FF F6 (Yes / No, default No) or 0,
// FF FF, a pad to an even offset, then the page's trailer word (0x1000 = a page follows, 0x9000 = the last). -1 = does not fit
static int RzRevPage(unsigned char *out, int n, int k, const char *s, int ask, unsigned trailer)
{
    int len = 0;
    while (s[len]) ++len;
    if (k < 0 || k + 2 + 2 * len + 7 > n) return -1;
    out[k++] = 0x00, out[k++] = 0x80;
    for (; *s; ++s) {
        if (*s == '{' || *s == '}') out[k++] = 0xFF, out[k++] = *s == '{' ? 0x01 : 0x00;
        else out[k++] = *s == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)*s);
    }
    if (ask) out[k++] = 0xFF, out[k++] = 0xF6;
    out[k++] = 0xFF, out[k++] = 0xFF;
    if (k & 1) out[k++] = 0;
    out[k++] = (unsigned char)trailer, out[k++] = (unsigned char)(trailer >> 8);
    return k;
}
// the message of line 0 / 1; out must be 2-byte aligned (the game reads the trailer as a word). Bytes written, 0 = does not fit
static int RzRevMsg(unsigned char *out, int n, int line)
{
    int k;
    if (line == 1) k = RzRevPage(out, n, 0, "You got the {Revolver}.", 0, 0x9000u);
    else k = RzRevPage(out, n, RzRevPage(out, n, 0, "There's a revolver here.", 0, 0x1000u), "Take the revolver?", 1, 0x9000u);
    return k > 0 ? k : 0;
}
// which visit's script a room start belongs to (gRoomScripts[room] against the scans): 0 / 1, -1 = neither
static int RzVisitOfRoom(const RzScan *v0, const RzScan *v1, int room, unsigned start)
{
    if (room < 0 || room >= RZ_ROOMS || !start) return -1;
    if (v0 && v0->roomStart[room] == start) return 0;
    if (v1 && v1->roomStart[room] == start) return 1;
    return -1;
}

#endif
